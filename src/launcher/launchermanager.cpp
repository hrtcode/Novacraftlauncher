#include "launchermanager.h"
#include "mojangapi.h"
#include "assetdownloader.h"
#include "javautils.h"
#include "accountmanager.h"
#include "microsoftauth.h"
#include <QPointer>
#include <QMetaObject>
#include <memory>

#include <QStandardPaths>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QTimer>
#include <QSettings>
#include <QProcessEnvironment>
#include <QDebug>

namespace {
class LocalVersionObj : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString id READ id CONSTANT)
    Q_PROPERTY(QString type READ type CONSTANT)
    Q_PROPERTY(QDateTime releaseTime READ releaseTime CONSTANT)
public:
    explicit LocalVersionObj(QObject *parent = nullptr) : QObject(parent) {}
    QString id() const { return m_id; }
    QString type() const { return m_type; }
    QDateTime releaseTime() const { return m_release; }
    void set(const QString &id, const QString &t, const QDateTime &r) {
        m_id = id; m_type = t; m_release = r;
    }
private:
    QString m_id, m_type;
    QDateTime m_release;
};
class NewsItemObj : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString title READ title CONSTANT)
    Q_PROPERTY(QString summary READ summary CONSTANT)
    Q_PROPERTY(QString url READ url CONSTANT)
    Q_PROPERTY(QDateTime date READ date CONSTANT)
public:
    explicit NewsItemObj(QObject *parent = nullptr) : QObject(parent) {}
    QString title() const { return m_title; }
    QString summary() const { return m_summary; }
    QString url() const { return m_url; }
    QDateTime date() const { return m_date; }
    void set(const QString &t, const QString &s, const QString &u, const QDateTime &d) {
        m_title=t; m_summary=s; m_url=u; m_date=d;
    }
private:
    QString m_title, m_summary, m_url;
    QDateTime m_date;
};
}

LauncherManager::LauncherManager(QObject *parent) : QObject(parent)
{
    // 启动时检测本地 .minecraft，优先复用
    QSettings s("NovaCraft", "NovaCraftLauncher");
    const QString savedRoot = s.value("gameRoot").toString();
    QString defaultRoot = QDir(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation))
                          .filePath("versions");
    // 探测系统标准 .minecraft（用户之前装过 MC 的话这里会有真实资源）
    QString mcHome;
#ifdef Q_OS_WIN
    mcHome = QDir::homePath() + "/AppData/Roaming/.minecraft";
#elif defined(Q_OS_MAC)
    mcHome = QDir::homePath() + "/Library/Application Support/minecraft";
#else
    mcHome = QDir::homePath() + "/.minecraft";
#endif
    if (QDir(mcHome).exists()) defaultRoot = mcHome;  // 优先用真实 .minecraft
    m_gameRoot = savedRoot.isEmpty() ? defaultRoot : savedRoot;
    QDir().mkpath(m_gameRoot);

    m_currentVersionId = s.value("currentVersionId", "1.20.4").toString();
    m_currentUsername  = s.value("currentUsername", "Player").toString();
    m_jvmArgs          = s.value("jvmArgs",
        "-XX:+UnlockExperimentalVMOptions -XX:+UseG1GC -XX:MaxGCPauseMillis=50").toString();
    m_memoryMB         = s.value("memoryMB", 4096).toInt();

    // 启动时确保 .minecraft 全部子目录齐全（缺啥建啥）
    ensureMinecraftStructure(m_gameRoot);

    connect(&m_game, &QProcess::readyReadStandardOutput, this, [this]() {
        const QByteArray data = m_game.readAllStandardOutput();
        const QStringList lines = QString::fromLocal8Bit(data).split('\n', Qt::SkipEmptyParts);
        for (const QString &l : lines) {
            emit logLine(l);
            emit logProgress(l);
        }
    });
    connect(&m_game, &QProcess::readyReadStandardError, this, [this]() {
        const QByteArray data = m_game.readAllStandardError();
        const QStringList lines = QString::fromLocal8Bit(data).split('\n', Qt::SkipEmptyParts);
        for (const QString &l : lines) emit logLine(l);
    });
    connect(&m_game, &QProcess::errorOccurred, this, [this](QProcess::ProcessError e) {
        emit error(QStringLiteral("进程错误: %1").arg(int(e)));
    });
    connect(&m_game, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, [this](int code, QProcess::ExitStatus) {
        setGameRunning(false);
        emit gameExited(code);
        emit notify(QStringLiteral("游戏已退出（code=%1）").arg(code));
    });
}

void LauncherManager::setMojangApi(MojangApi *api)
{
    m_api = api;
    if (m_api) {
        connect(m_api, &MojangApi::versionJsonReady, this, [this](const QString &id) {
            // 缓存最新拉到的 json 写入文件
            const QJsonObject o = m_api->currentVersionJson();
            if (o.isEmpty()) return;
            const QString vDir = versionDirectory(id);
            QDir().mkpath(vDir);
            const QString p = QDir(vDir).filePath(id + ".json");
            QFile f(p);
            if (f.open(QIODevice::WriteOnly)) {
                f.write(QJsonDocument(o).toJson(QJsonDocument::Indented));
                f.close();
            }
            m_cachedVersionJson = o;
            refreshLocal();
        });
    }
}

void LauncherManager::setAssetDownloader(AssetDownloader *d)
{
    m_dl = d;
    if (m_dl) {
        connect(m_dl, &AssetDownloader::batchFinished, this,
                [this](int ok, int total) {
            onAssetBatchDone(ok, total, m_currentVersionId);
        });
        connect(m_dl, &AssetDownloader::notify, this, &LauncherManager::notify);
        connect(m_dl, &AssetDownloader::error,  this, &LauncherManager::error);
        connect(m_dl, &AssetDownloader::progress,this, &LauncherManager::progress);
    }
}

void LauncherManager::setJavaUtils(JavaUtils *j) { m_java = j; }
void LauncherManager::setAccountManager(AccountManager *a) { m_accounts = a; }
void LauncherManager::setMicrosoftAuth(MicrosoftAuth *a)
{
    m_msauth = a;
    if (m_msauth) {
        // 启动 1.5s 后尝试静默 refresh（PCL 行为）
        QTimer::singleShot(1500, m_msauth, [m = QPointer<MicrosoftAuth>(m_msauth)]() {
            if (m && !m->m_msRefreshToken.isEmpty()) m->silentRefresh();
        });
    }
}

void LauncherManager::setCurrentVersionId(const QString &v) {
    {
        QFile f("D:/NovaCraftLauncher/startup.log");
        if (f.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text)) {
            QTextStream(&f) << QDateTime::currentDateTime().toString("HH:mm:ss.zzz")
                            << " LauncherManager::setCurrentVersionId: '" << v << "' (was '" << m_currentVersionId << "')\n";
        }
    }
    if (m_currentVersionId == v) return;
    m_currentVersionId = v;
    emit currentVersionIdChanged();
    QSettings s("NovaCraft", "NovaCraftLauncher");
    s.setValue("currentVersionId", v);
}

void LauncherManager::setCurrentUsername(const QString &u) {
    if (m_currentUsername == u) return;
    m_currentUsername = u;
    emit currentUsernameChanged();
    QSettings s("NovaCraft", "NovaCraftLauncher");
    s.setValue("currentUsername", u);
}

void LauncherManager::setJvmArgs(const QString &s) {
    if (m_jvmArgs == s) return;
    m_jvmArgs = s;
    emit jvmArgsChanged();
    QSettings st("NovaCraft", "NovaCraftLauncher");
    st.setValue("jvmArgs", s);
}

void LauncherManager::setMemoryMB(int m) {
    if (m_memoryMB == m) return;
    m_memoryMB = m;
    emit memoryMBChanged();
    QSettings st("NovaCraft", "NovaCraftLauncher");
    st.setValue("memoryMB", m);
}

void LauncherManager::setGameRoot(const QString &r) {
    if (m_gameRoot == r) return;
    m_gameRoot = r;
    emit gameRootChanged();
    QDir().mkpath(m_gameRoot);
    ensureMinecraftStructure(m_gameRoot);
    QSettings st("NovaCraft", "NovaCraftLauncher");
    st.setValue("gameRoot", r);
}

void LauncherManager::setJavaPath(const QString &p) {
    if (m_javaPath == p) return;
    m_javaPath = p;
    emit javaPathChanged();
    QSettings st("NovaCraft", "NovaCraftLauncher");
    st.setValue("javaPath", p);
}

QString LauncherManager::versionsRoot() const { return m_gameRoot; }
QString LauncherManager::versionDirectory(const QString &id) const {
    return QDir(m_gameRoot).filePath(id);
}

QJsonObject LauncherManager::readVersionJson(const QString &id) const
{
    const QString p = QDir(versionDirectory(id)).filePath(id + ".json");
    QFile f(p);
    if (!f.open(QIODevice::ReadOnly)) return {};
    return QJsonDocument::fromJson(f.readAll()).object();
}

void LauncherManager::refreshLocal()
{
    scanLocalVersions();
    emit versionsChanged();
}

int LauncherManager::scanLocalMinecraft()
{
    auto diag = [](const QString &s) {
        QFile f("D:/NovaCraftLauncher/startup.log");
        if (f.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text)) {
            QTextStream(&f) << QDateTime::currentDateTime().toString("HH:mm:ss.zzz")
                            << " [scan] " << s << "\n";
        }
    };

    // 探测标准 .minecraft 位置
    QStringList candidates;
#ifdef Q_OS_WIN
    candidates << QDir::homePath() + "/AppData/Roaming/.minecraft";
#elif defined(Q_OS_MAC)
    candidates << QDir::homePath() + "/Library/Application Support/minecraft";
#else
    candidates << QDir::homePath() + "/.minecraft";
#endif
    // 也允许用户环境变量自定义
    const QString envMc = qEnvironmentVariable("MINECRAFT_HOME");
    if (!envMc.isEmpty()) candidates.prepend(envMc);

    QString found;
    for (const QString &c : candidates) {
        if (QDir(c).exists() && QDir(c + "/versions").exists()) {
            found = c;
            break;
        }
    }

    QStringList ids;
    if (found.isEmpty()) {
        diag("未发现本地 .minecraft");
        emit notify("未发现本地 .minecraft — 你可以在「资源中心→下载」从 Mojang 装一个");
        emit localVersionsScanned(ids, QString());
        return 0;
    }

    // 切到本地 .minecraft（如果当前不是它）
    if (m_gameRoot != found) {
        m_gameRoot = found;
        QSettings s("NovaCraft", "NovaCraftLauncher");
        s.setValue("gameRoot", found);
        emit gameRootChanged();
        diag("切换到本地 .minecraft: " + found);
    }

    // 扫 versions/<id>/：必须有 <id>.json + <id>.jar 才算有效安装
    QDir versionsDir(found + "/versions");
    const QFileInfoList dirs = versionsDir.entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot);
    for (const QFileInfo &fi : dirs) {
        const QString id = fi.fileName();
        const QString jsonPath = QDir(fi.absoluteFilePath()).filePath(id + ".json");
        const QString jarPath  = QDir(fi.absoluteFilePath()).filePath(id + ".jar");
        if (QFile::exists(jsonPath) && QFile::exists(jarPath)) {
            ids << id;
        }
    }
    diag(QString("本地 .minecraft 找到 %1 个有效安装: %2").arg(ids.size()).arg(ids.join(", ")));

    // 重新构建 qml 列表（用扫描结果）
    qDeleteAll(m_qmlVersions);
    m_qmlVersions.clear();
    for (const QString &id : ids) {
        const QString jsonPath = QDir(found + "/versions/" + id).filePath(id + ".json");
        QFile f(jsonPath);
        if (!f.open(QIODevice::ReadOnly)) continue;
        const QJsonObject o = QJsonDocument::fromJson(f.readAll()).object();
        auto *obj = new LocalVersionObj(this);
        obj->set(id, o.value("type").toString("release"),
                 QDateTime::fromString(o.value("releaseTime").toString(), Qt::ISODate));
        m_qmlVersions.append(obj);
    }
    emit versionsChanged();
    emit localVersionsScanned(ids, found);
    if (!ids.isEmpty()) {
        emit notify(QStringLiteral("已发现本地 .minecraft，共 %1 个版本：%2").arg(ids.size()).arg(ids.join(", ")));
    }
    return ids.size();
}

void LauncherManager::scanLocalVersions()
{
    qDeleteAll(m_qmlVersions);
    m_qmlVersions.clear();
    QDir d(m_gameRoot);
    if (!d.exists()) return;
    const QFileInfoList dirs = d.entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot);
    for (const QFileInfo &fi : dirs) {
        const QString id = fi.fileName();
        const QString jsonPath = QDir(fi.absoluteFilePath()).filePath(id + ".json");
        QFile f(jsonPath);
        if (!f.exists()) continue;
        if (!f.open(QIODevice::ReadOnly)) continue;
        const QJsonObject o = QJsonDocument::fromJson(f.readAll()).object();
        auto *obj = new LocalVersionObj(this);
        obj->set(id, o.value("type").toString("release"),
                 QDateTime::fromString(o.value("releaseTime").toString(), Qt::ISODate));
        m_qmlVersions.append(obj);
    }
}

void LauncherManager::refreshNews()
{
    qDeleteAll(m_qmlNews);
    m_qmlNews.clear();
    // 内置 MC 1.21 新闻（演示）
    auto *n1 = new NewsItemObj(this);
    n1->set("Minecraft 1.21.2 已发布",
            "新增千变万化的盆栽、试炼密室更新，以及全新 Mob Vote 生物获胜者：犰狳。",
            "https://www.minecraft.net/en-us/article/minecraft-1-21-2", QDateTime::currentDateTime());
    m_qmlNews.append(n1);
    auto *n2 = new NewsItemObj(this);
    n2->set("Minecraft Live 2025 即将到来",
            "10 月 18 日，10 周年纪念特别节目，与全球玩家一同揭晓新内容。",
            "https://www.minecraft.net/en-us/live", QDateTime::currentDateTime().addDays(-3));
    m_qmlNews.append(n2);
    auto *n3 = new NewsItemObj(this);
    n3->set("Java 版下载量突破 2 亿",
            "感谢每一位冒险家——Minecraft Java 版全球下载量正式突破 2 亿次。",
            "https://www.minecraft.net", QDateTime::currentDateTime().addDays(-7));
    m_qmlNews.append(n3);
    emit newsChanged();
}

void LauncherManager::installVersion(const QString &id)
{
    if (!m_api) { emit error("Mojang API 未初始化"); return; }
    setBusy(true);
    setStatus(QStringLiteral("正在准备安装 %1...").arg(id));
    // 拉 version json
    connect(m_api, &MojangApi::versionJsonReady, this,
            [this, id]() { downloadAssetsForVersion(id); },
            Qt::UniqueConnection);
    m_api->fetchVersionJson(id);
}

void LauncherManager::downloadAssetsForVersion(const QString &id)
{
    auto diag = [](const QString &s) {
        QFile f("D:/NovaCraftLauncher/startup.log");
        if (f.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text)) {
            QTextStream(&f) << QDateTime::currentDateTime().toString("HH:mm:ss.zzz")
                            << " [download] " << s << "\n";
        }
    };
    if (!m_dl) { setBusy(false); return; }
    const QJsonObject vo = readVersionJson(id);
    if (vo.isEmpty()) { setBusy(false); return; }
    m_cachedVersionJson = vo;
    const QJsonObject downloads = vo.value("downloads").toObject();

    int needed = 0;

    // 1) client.jar —— 缺才下
    {
        const QJsonObject c = downloads.value("client").toObject();
        if (!c.isEmpty()) {
            const QString jarPath = QDir(versionDirectory(id)).filePath("client.jar");
            if (!QFile::exists(jarPath)) {
                QStringList paths, urls, hashes;
                paths << "client.jar";
                urls  << c.value("url").toString();
                hashes << c.value("sha1").toString();
                m_dl->enqueueBatch(versionDirectory(id), paths, urls, hashes);
                ++needed;
            }
        }
    }

    // 2) libraries —— 缺才下
    const QJsonArray libs = vo.value("libraries").toArray();
    const QString libsRoot = QDir(m_gameRoot).filePath("libraries");
    QStringList libPaths, libUrls, libHashes;
    for (const auto &v : libs) {
        const QJsonObject lo = v.toObject();
        const QJsonObject art = lo.value("downloads").toObject().value("artifact").toObject();
        if (art.isEmpty()) continue;
        const QString p = art.value("path").toString();
        if (p.isEmpty()) continue;
        const QString abs = QDir(libsRoot).filePath(p);
        if (QFile::exists(abs)) continue;  // 已有
        libPaths << p;
        libUrls  << art.value("url").toString();
        libHashes<< art.value("sha1").toString();
    }
    if (!libPaths.isEmpty()) {
        m_dl->enqueueBatch(libsRoot, libPaths, libUrls, libHashes);
        needed += libPaths.size();
    }

    // 3) asset index —— 缺才下
    const QJsonObject assetIdx = vo.value("assetIndex").toObject();
    if (!assetIdx.isEmpty()) {
        const QString idxId  = assetIdx.value("id").toString();
        const QString idxPath = QDir(QDir(m_gameRoot).filePath("assets/indexes")).filePath(idxId + ".json");
        if (!QFile::exists(idxPath)) {
            QStringList p, u, h;
            p << QString("indexes/%1.json").arg(idxId);
            u << assetIdx.value("url").toString();
            h << assetIdx.value("sha1").toString();
            m_dl->enqueueBatch(QDir(m_gameRoot).filePath("assets"), p, u, h);
            ++needed;
        }
    }

    if (needed == 0) {
        diag("所有资源已存在，跳过下载");
        setStatus(QStringLiteral("版本 %1 资源齐全，可以启动了").arg(id));
        setBusy(false);
        emit notify(QStringLiteral("版本 %1 资源齐全").arg(id));
        return;
    }
    diag(QString("需要下载 %1 个资源").arg(needed));
    setStatus(QStringLiteral("正在补齐 %1 的资源（%2 个文件）...").arg(id).arg(needed));
    emit notify(QStringLiteral("开始下载 %1 个缺失资源").arg(needed));
}

void LauncherManager::onAssetBatchDone(int ok, int total, const QString &versionId)
{
    Q_UNUSED(ok); Q_UNUSED(total); Q_UNUSED(versionId);
    setStatus("资源下载完成，可以启动了");
    setBusy(false);
    setProgress(100);
    refreshLocal();
    emit notify(QStringLiteral("版本 %1 已就绪").arg(versionId));
}

void LauncherManager::launch()
{
    auto diag = [this](const QString &s) {
        QFile f("D:/NovaCraftLauncher/startup.log");
        if (f.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text)) {
            QTextStream(&f) << QDateTime::currentDateTime().toString("HH:mm:ss.zzz")
                            << " " << s << "\n";
        }
    };
    diag(QString("launch() called, currentVersion=%1, javaPath=%2").arg(m_currentVersionId, m_javaPath));
    if (m_gameRunning) { emit error("游戏已经在运行"); diag("error: gameRunning"); return; }
    const QString id = m_currentVersionId;
    const QString vDir = versionDirectory(id);
    const QJsonObject vo = readVersionJson(id);
    if (vo.isEmpty()) {
        diag(QString("error: version %1 not installed (json missing)").arg(id));
        if (m_api) {
            // 自动从 Mojang 拉 version.json（非 fabric/forge）
            if (id.contains("fabric") || id.contains("forge") || id.contains("quilt")) {
                emit error(QStringLiteral("版本 %1 是 mod 加载器版本，请先在「资源中心→下载」安装对应的原版，然后我会自动组合").arg(id));
            } else {
                emit notify(QStringLiteral("版本 %1 缺失配置，正在从 Mojang 拉取...").arg(id));
                auto handler = std::make_shared<bool>(false);
                auto conn = connect(m_api, &MojangApi::versionJsonReady, this,
                                    [this, id, handler](const QString &vid) {
                    if (*handler || vid != id) return;
                    *handler = true;
                    emit notify(QStringLiteral("已拉到 %1 的配置，正在准备启动...").arg(id));
                    QTimer::singleShot(200, this, [this]() { launch(); });
                });
                QTimer::singleShot(30000, this, [this, conn, handler]() {
                    if (!*handler) {
                        QObject::disconnect(conn);
                        emit error("Mojang 拉取超时，请检查网络");
                    }
                });
                m_api->fetchVersionJson(id);
            }
        } else {
            emit error(QStringLiteral("版本 %1 未安装，请先在「资源中心→下载」安装").arg(id));
        }
        return;
    }
    QString java = m_javaPath;
    if (java.isEmpty() && m_java) java = m_java->defaultJavaPath();
    if (java.isEmpty() || !QFile::exists(java)) {
        diag(QString("error: java not found, javaPath='%1', m_java=%2").arg(java, m_java ? "set" : "null"));
        emit error("未找到 Java，请先在「设置」中指定或下载");
        return;
    }

    // 构建 classpath —— 缺的自动用 m_dl 补齐
    QStringList classpath;
    const QString clientJar = QDir(vDir).filePath("client.jar");
    bool needAssets = false;
    if (!QFile::exists(clientJar)) {
        diag("client.jar 缺失，自动下载");
        needAssets = true;
    } else {
        classpath << clientJar;
    }
    const QJsonArray libs = vo.value("libraries").toArray();
    const QString libsRoot = QDir(m_gameRoot).filePath("libraries");
    for (const auto &v : libs) {
        const QJsonObject art = v.toObject().value("downloads").toObject().value("artifact").toObject();
        const QString p = art.value("path").toString();
        if (p.isEmpty()) continue;
        const QString abs = QDir(libsRoot).filePath(p);
        if (QFile::exists(abs)) {
            classpath << abs;
        } else {
            needAssets = true;
        }
    }
    if (needAssets && m_dl) {
        diag("缺资源，自动补齐（launch 会在 batchFinished 后重试）");
        // 监听 batchFinished 一次，下载完后自动 launch
        auto pending = std::make_shared<bool>(false);
        auto conn = connect(m_dl, &AssetDownloader::batchFinished, this,
                            [this, pending](int /*ok*/, int /*total*/) {
            if (*pending) return;
            *pending = true;
            emit notify("资源补齐完成，正在启动...");
            QTimer::singleShot(300, this, [this]() { launch(); });
        });
        QTimer::singleShot(120000, this, [this, conn, pending]() {
            if (!*pending) {
                QObject::disconnect(conn);
                emit error("资源下载超时");
            }
        });
        downloadAssetsForVersion(id);
        return;
    }
    if (classpath.isEmpty()) {
        emit error("classpath 为空，请先下载资源");
        return;
    }

    // 真实主类
    const QString mainClass = vo.value("mainClass").toString("net.minecraft.client.main.Main");

    // 资源目录
    const QString assetsDir = QDir(m_gameRoot).filePath("assets");
    const QString assetIndex = vo.value("assets").toString();

    // 启动参数
    QStringList args;
    // JVM
    const QStringList memArgs = m_jvmArgs.split(' ', Qt::SkipEmptyParts);
    args << memArgs;
    args << "-Xms512m";
    args << QString("-Xmx%1m").arg(m_memoryMB);
    args << "-cp" << classpath.join(';');
    // 额外原生路径
    args << QString("-Djava.library.path=%1").arg(QDir(vDir).filePath("natives"));

    // 主类
    args << mainClass;

    // 游戏参数（新版 mojang arguments）
    QString username = m_currentUsername;
    if (m_accounts) {
        const auto acct = m_accounts->currentAccount();
        if (acct) username = m_accounts->currentUsername();
    }
    args << "--username" << username;
    args << "--version" << id;
    args << "--gameDir" << m_gameRoot;
    args << "--assetsDir" << assetsDir;
    args << "--assetIndex" << assetIndex;
    args << "--uuid" << QString("%1-0000-0000-0000-000000000000").arg(username);
    args << "--accessToken" << "0";
    args << "--userType" << "legacy";
    args << "--versionType" << "release";
    // 旧版兼容
    args << "--width" << "854";
    args << "--height" << "480";

    setStatus(QStringLiteral("正在启动 %1...").arg(id));
    emit notify(QStringLiteral("Java: %1").arg(java));
    emit notify(QStringLiteral("类路径: %1 个库").arg(classpath.size()));

    m_game.setWorkingDirectory(m_gameRoot);
    m_game.start(java, args);
    if (!m_game.waitForStarted(3000)) {
        emit error("Java 启动失败：" + m_game.errorString());
        return;
    }
    setGameRunning(true);
    m_gameWindowTitle = QStringLiteral("Minecraft %1 - %2").arg(id, username);
    emit gameWindowTitleChanged();
    emit gameStarted();
    setStatus("游戏运行中");
}

void LauncherManager::stop()
{
    if (!m_gameRunning) return;
    m_game.terminate();
    if (!m_game.waitForFinished(3000)) m_game.kill();
    setGameRunning(false);
    setStatus("游戏已停止");
}

void LauncherManager::setStatus(const QString &s)
{
    if (m_status == s) return;
    m_status = s;
    emit statusMessageChanged();
}

void LauncherManager::setBusy(bool b)
{
    if (m_busy == b) return;
    m_busy = b;
    emit busyChanged();
}

void LauncherManager::ensureMinecraftStructure(const QString &root)
{
    const QString base = root.isEmpty() ? m_gameRoot : root;
    if (base.isEmpty()) return;

    // 标准 .minecraft 子目录
    static const char* const kDirs[] = {
        "",                  // 根目录本身
        "versions",
        "libraries",
        "assets",
        "assets/indexes",
        "assets/objects",
        "mods",
        "saves",
        "logs",
        "resourcepacks",
        "shaderpacks",
        "crash-reports",
        "screenshots",
        "natives",
        "server",
    };
    QDir d(base);
    if (!d.exists()) {
        // 顺便创建 .minecraft 根目录（如果不存在）
        QDir().mkpath(base);
    }
    int created = 0;
    for (const char* sub : kDirs) {
        const QString path = sub[0] ? (base + "/" + QString::fromUtf8(sub)) : base;
        if (!QDir(path).exists()) {
            if (QDir().mkpath(path)) ++created;
        }
    }
    // 标记 .minecraft 存在
    {
        QFile f("D:/NovaCraftLauncher/startup.log");
        if (f.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text)) {
            QTextStream(&f) << QDateTime::currentDateTime().toString("HH:mm:ss.zzz")
                             << " ensureMinecraftStructure: " << base
                             << " created " << created << " dirs\n";
        }
    }
    qInfo() << "ensureMinecraftStructure:" << base << "created" << created << "dirs";
}

void LauncherManager::setGameRunning(bool r)
{
    if (m_gameRunning == r) return;
    m_gameRunning = r;
    emit gameRunningChanged();
    if (r) {
        // 启动瞬间记下时间，作为 lastLaunch
        m_lastLaunch = QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm");
        emit lastLaunchChanged();
    }
}

void LauncherManager::setProgress(int p)
{
    p = qBound(0, p, 100);
    if (m_progress == p) return;
    m_progress = p;
    emit progressChanged();
}

void LauncherManager::buildClasspathAndLaunch(const QString &)
{
    // 实际在 launch() 里完成
}

// AUTOMOC 包含模式：cpp 里的 inline Q_OBJECT 类需要这个
#include "launchermanager.moc"

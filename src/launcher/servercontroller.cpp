#include "servercontroller.h"

#include <QCoreApplication>
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QFile>
#include <QFileInfo>
#include <QDir>
#include <QStandardPaths>
#include <QSettings>
#include <QDebug>
#include <QUrl>
#include <QUuid>
#include <QNetworkRequest>
#include <functional>
#include <algorithm>

namespace {
    QString safeName(const QString &s)
    {
        QString out;
        for (const QChar &c : s) {
            if (c.isLetterOrNumber() || c == ' ' || c == '-' || c == '_')
                out.append(c);
        }
        out = out.trimmed().replace(' ', "_");
        return out.isEmpty() ? "server" : out;
    }
}

ServerController::ServerController(QObject *parent) : QObject(parent)
{
    connect(&m_proc, &QProcess::readyReadStandardOutput, this, [this]() {
        const QStringList lines = QString::fromLocal8Bit(m_proc.readAllStandardOutput())
                                    .split('\n', Qt::SkipEmptyParts);
        for (const QString &l : lines) appendLog(l);
    });
    connect(&m_proc, &QProcess::readyReadStandardError, this, [this]() {
        const QStringList lines = QString::fromLocal8Bit(m_proc.readAllStandardError())
                                    .split('\n', Qt::SkipEmptyParts);
        for (const QString &l : lines) appendLog(l);
    });
    connect(&m_proc, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, [this](int, QProcess::ExitStatus) {
        m_status = "已停止";
        emit statusChanged();
        emit runningChanged();
        appendLog("[NovaCraft] 服务端进程已退出");
    });
    // 内置兜底版本清单（联网失败时使用）
    m_serverVersions = QStringList{
        "1.21.5","1.21.4","1.21.3","1.21.1","1.21",
        "1.20.6","1.20.5","1.20.4","1.20.2","1.20.1","1.20",
        "1.19.4","1.19.2","1.18.2","1.17.1","1.16.5","1.12.2"
    };

    loadInstances();
    // 启动时自动拉取最新版本清单
    fetchServerVersions();
}

ServerController::~ServerController()
{
    if (m_proc.state() != QProcess::NotRunning) m_proc.kill();
}

// ---------- 路径 ----------
QString ServerController::appDir() const
{
    return QCoreApplication::applicationDirPath();
}

QString ServerController::serverRoot() const
{
    return QDir(appDir()).filePath("server");
}

QString ServerController::defaultDirFor(const QString &name) const
{
    return QDir(serverRoot()).filePath(safeName(name));
}

// ---------- 实例管理 ----------
ServerInstance *ServerController::findInstance(const QString &id)
{
    for (auto &i : m_instances)
        if (i.id == id) return &i;
    return nullptr;
}

const ServerInstance *ServerController::findInstance(const QString &id) const
{
    for (const auto &i : m_instances)
        if (i.id == id) return &i;
    return nullptr;
}

QVariant ServerController::cur(const QString &field) const
{
    const ServerInstance *inst = findInstance(m_selectedId);
    if (!inst) {
        // 默认值
        if (field == "version")      return "1.20.4";
        if (field == "port")         return 25565;
        if (field == "maxPlayers")   return 20;
        if (field == "gameMode")     return "survival";
        if (field == "difficulty")   return "normal";
        if (field == "pvp")          return true;
        if (field == "motd")         return "Nova Craft Server";
        return QVariant();
    }
    if (field == "version")      return inst->version;
    if (field == "port")         return inst->port;
    if (field == "maxPlayers")   return inst->maxPlayers;
    if (field == "gameMode")     return inst->gameMode;
    if (field == "difficulty")   return inst->difficulty;
    if (field == "pvp")          return inst->pvp;
    if (field == "motd")         return inst->motd;
    return QVariant();
}

QString ServerController::selectedName() const
{
    auto *i = findInstance(m_selectedId);
    return i ? i->name : QString();
}
QString ServerController::selectedVersion() const
{
    auto *i = findInstance(m_selectedId);
    return i ? i->version : QString();
}
QString ServerController::selectedCoreType() const
{
    auto *i = findInstance(m_selectedId);
    return i ? i->coreType : QString();
}

void ServerController::loadInstances()
{
    m_instances.clear();
    QDir().mkpath(serverRoot());
    const QString path = QDir(serverRoot()).filePath("instances.json");
    QFile f(path);
    if (f.open(QIODevice::ReadOnly)) {
        const QJsonArray arr = QJsonDocument::fromJson(f.readAll()).array();
        for (const auto &v : arr) {
            const QJsonObject o = v.toObject();
            ServerInstance inst;
            inst.id          = o.value("id").toString();
            inst.name        = o.value("name").toString();
            inst.version     = o.value("version").toString();
            inst.coreType    = o.value("coreType").toString();
            inst.port        = o.value("port").toInt(25565);
            inst.maxPlayers  = o.value("maxPlayers").toInt(20);
            inst.gameMode    = o.value("gameMode").toString("survival");
            inst.difficulty  = o.value("difficulty").toString("normal");
            inst.pvp         = o.value("pvp").toBool(true);
            inst.motd        = o.value("motd").toString("Nova Craft Server");
            inst.dir         = o.value("dir").toString();
            m_instances.append(inst);
        }
        f.close();
    }
    refreshQmlInstances();
}

void ServerController::saveInstances()
{
    QJsonArray arr;
    for (const auto &i : m_instances) {
        QJsonObject o;
        o["id"]         = i.id;
        o["name"]       = i.name;
        o["version"]    = i.version;
        o["coreType"]   = i.coreType;
        o["port"]       = i.port;
        o["maxPlayers"] = i.maxPlayers;
        o["gameMode"]   = i.gameMode;
        o["difficulty"] = i.difficulty;
        o["pvp"]        = i.pvp;
        o["motd"]       = i.motd;
        o["dir"]        = i.dir;
        arr.append(o);
    }
    QDir().mkpath(serverRoot());
    QFile f(QDir(serverRoot()).filePath("instances.json"));
    if (f.open(QIODevice::WriteOnly))
        f.write(QJsonDocument(arr).toJson(QJsonDocument::Indented));
}

void ServerController::refreshQmlInstances()
{
    m_qmlInstances.clear();
    for (const auto &i : m_instances) {
        QVariantMap m;
        m["id"]           = i.id;
        m["name"]         = i.name;
        m["version"]      = i.version;
        m["coreType"]     = i.coreType;
        m["dir"]          = i.dir;
        m["ready"]        = QFile::exists(QDir(i.dir).filePath("server.jar"));
        m["eulaAccepted"] = i.eulaAccepted;
        m_qmlInstances.append(m);
    }
    emit instancesChanged();
}

void ServerController::applyInstanceToCurrent(ServerInstance *inst)
{
    if (!inst) return;
    m_serverDir = inst->dir;
    m_serverJar = QDir(m_serverDir).filePath("server.jar");
    QFile f(QDir(m_serverDir).filePath("eula.txt"));
    bool eula = false;
    if (f.open(QIODevice::ReadOnly)) {
        while (!f.atEnd()) {
            const QString l = QString::fromUtf8(f.readLine());
            if (l.contains("eula="))
                eula = l.mid(l.indexOf("eula=") + 5).trimmed() == "true";
        }
        f.close();
    }
    inst->eulaAccepted = eula;
    m_eulaAccepted = eula;
    inst->ready = QFile::exists(m_serverJar);
    m_ready = inst->ready;
    m_status = m_ready ? (eula ? "已就绪" : "待同意 EULA") : "未下载核心";

    emit statusChanged();
    emit eulaAcceptedChanged();
    emit selectedChanged();
    emit serverVersionChanged();
    emit serverPortChanged();
    emit maxPlayersChanged();
    emit gameModeChanged();
    emit difficultyChanged();
    emit pvpChanged();
    emit motdChanged();
    refreshQmlInstances();
}

void ServerController::refreshSelectedReady()
{
    auto *inst = findInstance(m_selectedId);
    if (inst) {
        inst->ready = QFile::exists(m_serverJar);
        m_ready = inst->ready;
    }
    refreshQmlInstances();
}

void ServerController::addInstance(const QString &name,
                                   const QString &version,
                                   const QString &coreType)
{
    ServerInstance inst;
    inst.id = QUuid::createUuid().toString(QUuid::WithoutBraces).left(8);
    inst.name = name.isEmpty() ? "我的服务器" : name;
    inst.version = version.isEmpty() ? "1.20.4" : version;
    inst.coreType = (coreType == "purpur") ? "purpur" : "vanilla";

    // 计算唯一储存目录
    QString base = defaultDirFor(inst.name);
    QString dir = base;
    int n = 2;
    while (QFile::exists(dir) && !QDir(dir).entryList(QDir::NoDotAndDotDot).isEmpty()) {
        dir = QString("%1_%2").arg(base).arg(n++);
    }
    inst.dir = dir;
    QDir().mkpath(dir);

    // 初始 eula / properties / 启动脚本
    QFile ef(QDir(dir).filePath("eula.txt"));
    if (ef.open(QIODevice::WriteOnly))
        ef.write("# 由 NovaCraft 启动器生成，同意请点「同意 EULA」\neula=false\n");
    QFile pf(QDir(dir).filePath("server.properties"));
    if (pf.open(QIODevice::WriteOnly))
        pf.write(QString("server-port=%1\nmax-players=%2\n").arg(inst.port).arg(inst.maxPlayers).toUtf8());

    m_instances.append(inst);
    saveInstances();
    m_selectedId = inst.id;
    applyInstanceToCurrent(&inst);
    emit notify(QStringLiteral("已创建服务端「%1」，开始下载核心…").arg(inst.name));
    downloadCore();
}

void ServerController::removeInstance(const QString &id)
{
    for (int i = 0; i < m_instances.size(); ++i) {
        if (m_instances[i].id == id) {
            m_instances.removeAt(i);
            break;
        }
    }
    saveInstances();
    if (m_selectedId == id) {
        m_selectedId.clear();
        m_serverDir.clear();
        m_serverJar.clear();
        m_ready = false;
        m_eulaAccepted = false;
        emit selectedChanged();
        emit eulaAcceptedChanged();
    }
    refreshQmlInstances();
}

void ServerController::selectInstance(const QString &id)
{
    auto *inst = findInstance(id);
    if (!inst) return;
    m_selectedId = id;
    applyInstanceToCurrent(inst);
}

void ServerController::setInstanceDir(const QString &id, const QString &dir)
{
    auto *inst = findInstance(id);
    if (!inst || dir.isEmpty()) return;
    inst->dir = dir;
    QDir().mkpath(dir);
    saveInstances();
    if (id == m_selectedId) applyInstanceToCurrent(inst);
    else refreshQmlInstances();
}

void ServerController::downloadCore()
{
    auto *inst = findInstance(m_selectedId);
    if (!inst) { emit error("请先添加/选择一个服务端"); return; }
    m_serverDir = inst->dir;
    m_serverJar = QDir(m_serverDir).filePath("server.jar");
    QDir().mkpath(m_serverDir);
    (inst->coreType == "purpur") ? downloadPurpur() : downloadVanilla();
}

// ---------- 核心下载 ----------
void ServerController::downloadVanilla()
{
    m_status = "下载服务端中...";
    emit statusChanged();
    appendLog("[NovaCraft] 获取版本清单: " + selectedVersion());

    QNetworkRequest req{QUrl(QStringLiteral("https://launchermeta.mojang.com/mc/game/version_manifest.json"))};
    req.setRawHeader("User-Agent", "NovaCraft/1.0");
    auto *reply = m_nam.get(req);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        const bool ok = reply->error() == QNetworkReply::NoError && status == 200;
        if (!ok) {
            reply->deleteLater();
            emit error(QStringLiteral("获取版本清单失败 (HTTP %1)，请检查网络").arg(status));
            m_status = "下载失败"; emit statusChanged();
            return;
        }
        const QJsonObject m = QJsonDocument::fromJson(reply->readAll()).object();
        reply->deleteLater();
        const QJsonArray versions = m.value(QStringLiteral("versions")).toArray();
        QString verJsonUrl;
        for (const auto &v : versions) {
            const QJsonObject o = v.toObject();
            if (o.value(QStringLiteral("id")).toString() == selectedVersion()) {
                verJsonUrl = o.value(QStringLiteral("url")).toString();
                break;
            }
        }
        if (verJsonUrl.isEmpty()) {
            emit error(QStringLiteral("版本清单中找不到 %1，请换个版本").arg(selectedVersion()));
            m_status = "下载失败"; emit statusChanged();
            return;
        }
        fetchServerDownload(verJsonUrl);
    });
}

void ServerController::fetchServerDownload(const QString &verJsonUrl)
{
    QNetworkRequest req{QUrl(verJsonUrl)};
    req.setRawHeader("User-Agent", "NovaCraft/1.0");
    auto *reply = m_nam.get(req);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        const bool ok = reply->error() == QNetworkReply::NoError && status == 200;
        if (!ok) {
            reply->deleteLater();
            emit error(QStringLiteral("获取 %1 配置失败 (HTTP %2)").arg(selectedVersion()).arg(status));
            m_status = "下载失败"; emit statusChanged();
            return;
        }
        const QJsonObject vj = QJsonDocument::fromJson(reply->readAll()).object();
        reply->deleteLater();
        const QJsonObject srv = vj.value(QStringLiteral("downloads")).toObject()
                                   .value(QStringLiteral("server")).toObject();
        const QString sha1 = srv.value(QStringLiteral("sha1")).toString();
        const QString mojangUrl = srv.value(QStringLiteral("url")).toString();
        if (sha1.isEmpty() || mojangUrl.isEmpty()) {
            emit error(QStringLiteral("%1 没有官方服务端下载（快照/特殊版本？）").arg(selectedVersion()));
            m_status = "下载失败"; emit statusChanged();
            return;
        }
        QString mirror = mojangUrl;
        mirror.replace(QStringLiteral("https://piston-data.mojang.com"),
                       QStringLiteral("https://bmclapi2.bangbang93.com"));
        m_pendingMojangUrl = mojangUrl;
        appendLog(QStringLiteral("[NovaCraft] 开始下载 %1 服务端 (sha1 %2)")
                  .arg(selectedVersion(), sha1.left(8)));
        downloadJar(QUrl(mirror), "服务端下载完成（BMCLAPI 镜像）", true, QUrl(mojangUrl));
    });
}

void ServerController::downloadPurpur()
{
    m_status = "下载服务端中...";
    emit statusChanged();
    const QString ver = selectedVersion();
    appendLog("[NovaCraft] 查询 Purpur 构建: " + ver);
    QNetworkRequest req{QUrl(QStringLiteral("https://api.purpurmc.org/v2/purpur/%1").arg(ver))};
    req.setRawHeader("User-Agent", "NovaCraft/1.0");
    auto *reply = m_nam.get(req);
    connect(reply, &QNetworkReply::finished, this, [this, reply, ver]() {
        const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        const bool ok = reply->error() == QNetworkReply::NoError && status == 200;
        if (!ok) {
            reply->deleteLater();
            emit error(QStringLiteral("Purpur 构建查询失败 (HTTP %1)，该版本可能没有 Purpur 构建").arg(status));
            m_status = "下载失败"; emit statusChanged();
            return;
        }
        const QJsonObject o = QJsonDocument::fromJson(reply->readAll()).object();
        reply->deleteLater();
        const QString latest = o.value(QStringLiteral("builds")).toObject()
                                  .value(QStringLiteral("latest")).toString();
        if (latest.isEmpty()) {
            emit error(QStringLiteral("Purpur 没有 %1 的可用构建").arg(ver));
            m_status = "下载失败"; emit statusChanged();
            return;
        }
        const QUrl dl(QStringLiteral("https://api.purpurmc.org/v2/purpur/%1/%2/download").arg(ver, latest));
        appendLog(QStringLiteral("[NovaCraft] 开始下载 Purpur 服务端 (build %1)").arg(latest));
        downloadJar(dl, "服务端下载完成（Purpur）", false, QUrl());
    });
}

void ServerController::downloadJar(const QUrl &url, const QString &label,
                                   bool allowFallback, const QUrl &fallbackUrl)
{
    QNetworkRequest req(url);
    req.setRawHeader("User-Agent", "NovaCraft/1.0");
    auto *reply = m_nam.get(req);
    auto *file = new QFile(m_serverJar);
    if (!file->open(QIODevice::WriteOnly)) {
        delete file;
        emit error("无法写入 server.jar（目录不可写？）");
        return;
    }
    connect(reply, &QNetworkReply::readyRead, this, [file, reply]() {
        file->write(reply->readAll());
    });
    connect(reply, &QNetworkReply::finished, this, [this, file, reply, label, allowFallback, fallbackUrl]() {
        file->close();
        const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        const bool ok = reply->error() == QNetworkReply::NoError && status == 200;
        const QString errStr = reply->errorString();
        reply->deleteLater();
        file->deleteLater();
        if (ok) {
            emit notify(label);
            writeServerProperties();
            writeStartScripts();
            refreshSelectedReady();
        } else {
            QFile::remove(m_serverJar);
            if (allowFallback && !fallbackUrl.isEmpty()) {
                appendLog(QStringLiteral("[NovaCraft] 镜像下载失败 (HTTP %1)，回退 Mojang 官方").arg(status));
                downloadJar(fallbackUrl, "服务端下载完成", false, QUrl());
            } else {
                emit error(QStringLiteral("服务端下载失败: %1 (HTTP %2)").arg(errStr).arg(status));
                m_status = "下载失败";
                emit statusChanged();
            }
        }
    });
}

// ---------- 启动脚本 / properties ----------
void ServerController::writeServerProperties()
{
    auto *inst = findInstance(m_selectedId);
    if (!inst) return;
    const QString path = QDir(m_serverDir).filePath("server.properties");
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly)) return;
    QString content = QString(
        "server-port=%1\n"
        "max-players=%2\n"
        "view-distance=10\n"
        "gamemode=%3\n"
        "difficulty=%4\n"
        "pvp=%5\n"
        "motd=%6\n"
        "white-list=false\n"
        "online-mode=true\n"
        "enable-command-block=true\n"
        "enforce-whitelist=false\n"
    ).arg(inst->port).arg(inst->maxPlayers)
     .arg(inst->gameMode).arg(inst->difficulty)
     .arg(inst->pvp ? "true" : "false")
     .arg(inst->motd);
    f.write(content.toUtf8());
    f.close();
    m_status = "已就绪";
    emit statusChanged();
}

void ServerController::writeStartScripts()
{
    const QString sh = "#!/bin/bash\n"
                       "java -Xms1024M -Xmx2048M -jar server.jar nogui\n";
    const QString bat = "@echo off\r\n"
                        "java -Xms1024M -Xmx2048M -jar server.jar nogui\r\n"
                        "pause\r\n";
    QFile fsh(QDir(m_serverDir).filePath("start.sh"));
    if (fsh.open(QIODevice::WriteOnly)) { fsh.write(sh.toUtf8()); fsh.close(); }
    QFile fbat(QDir(m_serverDir).filePath("start.bat"));
    if (fbat.open(QIODevice::WriteOnly)) { fbat.write(bat.toUtf8()); fbat.close(); }
}

// ---------- 配置 setter ----------
void ServerController::syncInstanceFromCurrent() { saveInstances(); }

void ServerController::setServerVersion(const QString &v)
{
    auto *inst = findInstance(m_selectedId);
    if (!inst || inst->version == v) return;
    inst->version = v; saveInstances();
    emit serverVersionChanged();
}
void ServerController::setServerPort(int v)
{
    auto *inst = findInstance(m_selectedId);
    if (!inst || inst->port == v) return;
    inst->port = v; saveInstances();
    writeServerProperties();
    emit serverPortChanged();
}
void ServerController::setMaxPlayers(int v)
{
    auto *inst = findInstance(m_selectedId);
    if (!inst || inst->maxPlayers == v) return;
    inst->maxPlayers = v; saveInstances();
    writeServerProperties();
    emit maxPlayersChanged();
}
void ServerController::setGameMode(const QString &v)
{
    auto *inst = findInstance(m_selectedId);
    if (!inst || inst->gameMode == v) return;
    inst->gameMode = v; saveInstances();
    writeServerProperties();
    emit gameModeChanged();
}
void ServerController::setDifficulty(const QString &v)
{
    auto *inst = findInstance(m_selectedId);
    if (!inst || inst->difficulty == v) return;
    inst->difficulty = v; saveInstances();
    writeServerProperties();
    emit difficultyChanged();
}
void ServerController::setPvp(bool v)
{
    auto *inst = findInstance(m_selectedId);
    if (!inst || inst->pvp == v) return;
    inst->pvp = v; saveInstances();
    writeServerProperties();
    emit pvpChanged();
}
void ServerController::setMotd(const QString &v)
{
    auto *inst = findInstance(m_selectedId);
    if (!inst || inst->motd == v) return;
    inst->motd = v; saveInstances();
    writeServerProperties();
    emit motdChanged();
}
void ServerController::setJavaPath(const QString &v)
{
    if (m_javaPath == v) return;
    m_javaPath = v; emit javaPathChanged();
}

// ---------- 在线版本清单（自动获取）----------
void ServerController::fetchServerVersions()
{
    if (m_serverVersionsBusy) return;
    m_serverVersionsBusy = true;
    emit versionsBusyChanged();

    // 主源：Mojang 官方清单；备源：BMCLAPI 镜像
    const QStringList urls = {
        "https://launchermeta.mojang.com/mc/game/version_manifest_v2.json",
        "https://bmclapi2.bangbang93.com/mc/game/version_manifest_v2.json"
    };

    std::function<void(int)> tryNext = [&](int idx) {
        if (idx >= urls.size()) {
            m_serverVersionsBusy = false;
            emit versionsBusyChanged();
            emit notify(QStringLiteral("无法获取在线版本列表，使用内置列表"));
            return;
        }
        QNetworkRequest req{QUrl(urls[idx])};
        req.setRawHeader("User-Agent", "NovaCraft/1.0 (Minecraft Launcher)");
        req.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                         QNetworkRequest::NoLessSafeRedirectPolicy);
        QNetworkReply *reply = m_nam.get(req);
        connect(reply, &QNetworkReply::finished, this, [this, reply, idx, &tryNext]() {
            reply->deleteLater();
            if (reply->error() != QNetworkReply::NoError) { tryNext(idx + 1); return; }
            const QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
            if (!doc.isObject()) { tryNext(idx + 1); return; }
            const QJsonArray arr = doc.object().value("versions").toArray();
            struct Ver { QString id; QString time; };
            QVector<Ver> releases;
            for (const auto &v : arr) {
                const QJsonObject o = v.toObject();
                if (o.value("type").toString() == "release")
                    releases.append({o.value("id").toString(),
                                     o.value("releaseTime").toString()});
            }
            // 按发布时间倒序（最新在前）
            std::sort(releases.begin(), releases.end(),
                      [](const Ver &a, const Ver &b) { return a.time > b.time; });
            QStringList list;
            for (const auto &v : releases) list.append(v.id);
            if (!list.isEmpty()) {
                m_serverVersions = list;
                emit serverVersionsChanged();
                emit notify(QStringLiteral("已获取 %1 个服务端版本").arg(list.size()));
            }
            m_serverVersionsBusy = false;
            emit versionsBusyChanged();
        });
    };
    tryNext(0);
}

// ---------- EULA / 启动 / 停止 ----------
void ServerController::acceptEula()
{
    auto *inst = findInstance(m_selectedId);
    if (!inst) { emit error("请先选择一个服务端"); return; }
    QFile f(QDir(m_serverDir).filePath("eula.txt"));
    if (f.open(QIODevice::WriteOnly))
        f.write("# 由 NovaCraft 启动器同意\neula=true\n");
    inst->eulaAccepted = true;
    m_eulaAccepted = true;
    saveInstances();
    emit eulaAcceptedChanged();
    refreshQmlInstances();
    emit notify("已同意 Mojang EULA");
}

void ServerController::start()
{
    auto *inst = findInstance(m_selectedId);
    if (!inst) { emit error("请先添加一个服务端"); return; }
    if (m_serverDir.isEmpty() || !QFile::exists(m_serverJar)) {
        emit error("服务端核心未就绪，请先下载核心");
        return;
    }
    if (!m_eulaAccepted) {
        emit notify("请先勾选同意 Mojang EULA");
        return;
    }
    if (running()) { emit notify("服务端正在运行"); return; }
    if (m_javaPath.isEmpty()) m_javaPath = "java";
    writeServerProperties();   // 启动时确保配置最新
    QStringList args;
    args << "-Xms1024m" << "-Xmx2048m"
         << "-jar" << m_serverJar
         << "nogui";
    m_proc.setWorkingDirectory(m_serverDir);
    m_proc.start(m_javaPath, args);
    if (!m_proc.waitForStarted(3000)) {
        emit error("启动 Java 失败（请确认已安装 Java 并加入 PATH）");
        return;
    }
    m_status = "启动中";
    emit statusChanged();
    emit runningChanged();
    appendLog("[NovaCraft] 服务端进程已启动");
}

void ServerController::stop()
{
    if (m_proc.state() == QProcess::NotRunning) return;
    m_proc.write("stop\n");
    if (!m_proc.waitForFinished(5000)) {
        m_proc.terminate();
        if (!m_proc.waitForFinished(2000)) m_proc.kill();
    }
}

void ServerController::sendCommand(const QString &cmd)
{
    if (m_proc.state() == QProcess::NotRunning) { emit error("服务端未运行"); return; }
    m_proc.write((cmd + "\n").toUtf8());
}

void ServerController::setCoreType(const QString &v)
{
    auto *inst = findInstance(m_selectedId);
    if (!inst || inst->coreType == v) return;
    inst->coreType = (v == "purpur") ? "purpur" : "vanilla";
    saveInstances();
    emit selectedChanged();
    emit notify(QStringLiteral("核心已切换为 %1，重新下载中…").arg(inst->coreType));
    downloadCore();
}

void ServerController::appendLog(const QString &line)
{
    m_logLines.append(line);
    if (m_logLines.size() > 200) m_logLines.removeFirst();
    emit logLinesChanged();
    if (line.contains("Done", Qt::CaseInsensitive) &&
        line.contains("For help, type", Qt::CaseInsensitive)) {
        m_status = "运行中";
        emit statusChanged();
    }
}

// ---------- 插件安装（装到实例 plugins/ 或 mods/）----------
bool ServerController::installPlugin(const QString &instanceId,
                                     const QString &name,
                                     const QString &downloadUrl)
{
    auto *inst = findInstance(instanceId);
    if (!inst) { emit error("请先选择一个服务端再安装插件"); return false; }
    const QString sub = (inst->coreType == "fabric") ? "mods" : "plugins";
    const QString dir = QDir(inst->dir).filePath(sub);
    QDir().mkpath(dir);
    const QString fileName = name.isEmpty() ? "plugin.jar" : (safeName(name) + ".jar");
    const QString outPath = QDir(dir).filePath(fileName);

    QNetworkRequest req{QUrl(downloadUrl)};
    req.setRawHeader("User-Agent", "NovaCraft/1.0");
    auto *reply = m_nam.get(req);
    auto *file = new QFile(outPath);
    if (!file->open(QIODevice::WriteOnly)) {
        delete file;
        emit error("无法写入插件文件（目录不可写？）");
        return false;
    }
    connect(reply, &QNetworkReply::readyRead, this, [file, reply]() {
        file->write(reply->readAll());
    });
    connect(reply, &QNetworkReply::finished, this, [this, file, reply, name, outPath]() {
        file->close();
        const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        const bool ok = reply->error() == QNetworkReply::NoError && status == 200;
        reply->deleteLater();
        file->deleteLater();
        if (ok) {
            emit notify(QStringLiteral("已安装插件：%1 → %2").arg(name, outPath));
            appendLog("[NovaCraft] 插件已安装: " + name);
        } else {
            QFile::remove(outPath);
            emit error(QStringLiteral("插件下载失败 (HTTP %1): %2").arg(status).arg(name));
        }
    });
    return true;
}

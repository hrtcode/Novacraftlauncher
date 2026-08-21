#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QIcon>
#include <QFontDatabase>
#include <QFont>
#include <QQmlContext>
#include <QDir>
#include <QStandardPaths>
#include <QLoggingCategory>
#include <QtQml>
#include <QQmlError>
#include <QTranslator>
#include <QFile>
#include <QTextStream>
#include <QDateTime>
#include <QWindow>
#include <QTimer>
#include <QScreen>

#ifdef Q_OS_WIN
#  include <windows.h>
#  include <dwmapi.h>
#endif

#include "launcher/launchermanager.h"
#include "launcher/mojangapi.h"
#include "launcher/assetdownloader.h"
#include "launcher/javadownloader.h"
#include "launcher/downloadmanager.h"
#include "launcher/accountmanager.h"
#include "launcher/modmanager.h"
#include "launcher/versionmanager.h"
#include "launcher/javautils.h"
#include "launcher/easytiermanager.h"
#include "launcher/worldmanager.h"
#include "launcher/screenshotmanager.h"
#include "launcher/servermanager.h"
#include "launcher/resourcepackmanager.h"
#include "launcher/modpackmanager.h"
#include "launcher/modpackinstaller.h"
#include "launcher/musicplayer.h"
#include "launcher/crashanalyzer.h"
#include "launcher/servercontroller.h"
#include "launcher/pluginmarket.h"
#include "launcher/instancemanager.h"
#include "launcher/backgroundmanager.h"
#include "launcher/microsoftauth.h"

int main(int argc, char *argv[])
{
    // 启动诊断：把每一步写到日志文件（避免 stderr 被吞）
    auto logPath = qEnvironmentVariable("NCL_DIAG_LOG", "D:/NovaCraftLauncher/startup.log");
    auto logLine = [logPath](const QString &msg) {
        QFile f(logPath);
        if (!f.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text)) return;
        QTextStream(&f) << QDateTime::currentDateTime().toString("HH:mm:ss.zzz") << " " << msg << "\n";
    };
    logLine("=== main() entered, argv=" + QString::number(argc));

    QGuiApplication::setOrganizationName("NovaCraft");
    QGuiApplication::setOrganizationDomain("novacraft.app");
    QGuiApplication::setApplicationName("NovaCraftLauncher");
    QGuiApplication::setApplicationDisplayName("Nova Craft 启动器");
    logLine("org/app names set");

    QQuickStyle::setStyle("Basic");
    logLine("QQuickStyle set");

    QGuiApplication app(argc, argv);
    logLine("QGuiApplication constructed");
    app.setWindowIcon(QIcon(":/qt/qml/NovaCraftLauncher/resources/icons/logo.svg"));
    logLine("window icon set");

    // 多语言（可选）：如果编译时生成了 .qm 才加载，否则静默忽略
    QString lang = qEnvironmentVariable("NCL_LANG", "zh_CN");
    QTranslator tr;
    if (tr.load(QString(":/i18n/NovaCraft_%1.qm").arg(lang))) {
        QGuiApplication::installTranslator(&tr);
        logLine("translator loaded: " + lang);
    } else {
        logLine("translator not found (ok): " + lang);
    }

    const QStringList preferredFamilies = {
        "Microsoft YaHei UI", "PingFang SC", "Segoe UI Variable",
        "Segoe UI", "SF Pro Display", "SF Pro Text", "Inter", "Helvetica Neue"
    };
    for (const QString &family : preferredFamilies) {
        if (QFontDatabase::families().contains(family, Qt::CaseInsensitive)) {
            QFont f(family);
            f.setPointSize(10);
            app.setFont(f);
            break;
        }
    }

    const QString dataDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dataDir);

    // 启动页（默认 home；可被 NCL_INITIAL_PAGE=resources/accounts/... 覆盖，方便测试/截图）
    const QString initialPage = qEnvironmentVariable("NCL_INITIAL_PAGE", "home");

    QQmlApplicationEngine engine;

    // 后端单例
    MojangApi         mojangApi;
    AssetDownloader   assetDownloader;
    JavaDownloader    javaDownloader;
    LauncherManager   launcherManager;
    DownloadManager   downloadManager;
    AccountManager    accountManager;
    ModManager        modManager;
    VersionManager    versionManager;
    JavaUtils         javaUtils;
    EasyTierManager   easyTierManager;
    WorldManager      worldManager;
    ScreenshotManager screenshotManager;
    ServerManager     serverManager;
    ResourcePackManager resourcePackManager;
    ModpackManager    modpackManager;
    ModpackInstaller  modpackInstaller;
    MusicPlayer       musicPlayer;
    CrashAnalyzer     crashAnalyzer;
    ServerController  serverController;
    PluginMarket      pluginMarket;
    InstanceManager   instanceManager;
    BackgroundManager backgroundManager;
    MicrosoftAuth     microsoftAuth;

    // 注册单例给 QML
    auto ctx = engine.rootContext();
    ctx->setContextProperty("LauncherManager",     &launcherManager);
    ctx->setContextProperty("MojangApi",          &mojangApi);
    ctx->setContextProperty("AssetDownloader",    &assetDownloader);
    ctx->setContextProperty("JavaDownloader",     &javaDownloader);
    ctx->setContextProperty("DownloadManager",    &downloadManager);
    ctx->setContextProperty("AccountManager",     &accountManager);
    ctx->setContextProperty("ModManager",         &modManager);
    ctx->setContextProperty("VersionManager",     &versionManager);
    ctx->setContextProperty("JavaUtils",          &javaUtils);
    ctx->setContextProperty("EasyTierManager",    &easyTierManager);
    ctx->setContextProperty("WorldManager",       &worldManager);
    ctx->setContextProperty("ScreenshotManager",  &screenshotManager);
    ctx->setContextProperty("ServerManager",      &serverManager);
    ctx->setContextProperty("ResourcePackManager",&resourcePackManager);
    ctx->setContextProperty("ModpackManager",     &modpackManager);
    ctx->setContextProperty("ModpackInstaller",   &modpackInstaller);
    ctx->setContextProperty("MusicPlayer",        &musicPlayer);
    ctx->setContextProperty("CrashAnalyzer",      &crashAnalyzer);
    ctx->setContextProperty("ServerController",   &serverController);
    ctx->setContextProperty("PluginMarket",       &pluginMarket);
    pluginMarket.setServerController(&serverController);
    ctx->setContextProperty("InstanceManager",    &instanceManager);
    ctx->setContextProperty("BackgroundManager",  &backgroundManager);
    ctx->setContextProperty("MicrosoftAuth",      &microsoftAuth);
    ctx->setContextProperty("AppDataDir",         dataDir);
    ctx->setContextProperty("AppVersion",         QStringLiteral("2.9.0"));
    ctx->setContextProperty("AppBuildDate",       QStringLiteral(__DATE__));
    ctx->setContextProperty("AppLang",            lang);
    ctx->setContextProperty("AppAvailableLangs",  QStringList{"zh_CN", "en_US"});
    ctx->setContextProperty("InitialPage",        initialPage);
    const QString initialQuery = qEnvironmentVariable("NCL_INITIAL_QUERY");
    ctx->setContextProperty("InitialQuery",       initialQuery);
    const QString initialTab = qEnvironmentVariable("NCL_INITIAL_TAB");
    ctx->setContextProperty("InitialTab",         initialTab);

    // 装配 LauncherManager 的依赖
    launcherManager.setMojangApi(&mojangApi);
    launcherManager.setAssetDownloader(&assetDownloader);
    launcherManager.setJavaUtils(&javaUtils);
    launcherManager.setAccountManager(&accountManager);
    launcherManager.setMicrosoftAuth(&microsoftAuth);

    // 让 VersionManager 能调 MojangApi 联网
    versionManager.setMojangApi(&mojangApi);

    // 用户在 UI 切换 / 安装新版本 → 同步给 LauncherManager（launch 跟 VersionManager 走）
    QObject::connect(&versionManager, &VersionManager::currentVersionIdChanged,
                     &launcherManager, [&]() {
                         launcherManager.setCurrentVersionId(versionManager.currentVersionId());
                     });
    // 启动时同步一次（避免 QSettings 默认 1.20.4 跟 VersionManager 不一致）
    if (!versionManager.currentVersionId().isEmpty())
        launcherManager.setCurrentVersionId(versionManager.currentVersionId());

    // 启动时拉真 Mojang 清单（替换 VersionManager 里写死的 seedAvailable）
    mojangApi.refreshManifest();

    // 自动扫描本地 .minecraft，扫描到的版本同步到 VersionManager
    QObject::connect(&launcherManager, &LauncherManager::localVersionsScanned,
                     &versionManager, &VersionManager::addLocalMinecraftVersions);
    const int n = launcherManager.scanLocalMinecraft();
    logLine(QString("scanLocalMinecraft: found %1 versions in '%2'")
                .arg(n).arg(launcherManager.gameRoot()));

    // 测试用：NCL_TEST_DOWNLOAD=1 时启动后 enqueue 几个真实下载到 D:/NovaCraftLauncher/tmp_speedtest
    // 方便截图 / 验证多线程速度
    if (qEnvironmentVariableIntValue("NCL_TEST_DOWNLOAD") == 1) {
        QTimer::singleShot(2000, [&]() {
            const QString outDir = "D:/NovaCraftLauncher/tmp_speedtest";
            QDir().mkpath(outDir);
            // 4 个不同大小文件，验证多任务 + 多 range 并行
            // Cloudflare speed test endpoint（专门测带宽的，永远 200）
            downloadManager.enqueue(
                "https://speed.cloudflare.com/__down?bytes=10485760", outDir + "/cf_10m_a.dat", 16);  // 10MB
            downloadManager.enqueue(
                "https://speed.cloudflare.com/__down?bytes=10485760", outDir + "/cf_10m_b.dat", 16);  // 10MB
            downloadManager.enqueue(
                "https://speed.cloudflare.com/__down?bytes=5242880",  outDir + "/cf_5m.dat",   12);  // 5MB
            downloadManager.enqueue(
                "https://speed.cloudflare.com/__down?bytes=1048576",  outDir + "/cf_1m.dat",   8);   // 1MB
            logLine("NCL_TEST_DOWNLOAD: 4 downloads enqueued (10MB+10MB+5MB+1MB)");
        });
        // 速度日志：每 1s 打印当前总速度
        QTimer *speedLog = new QTimer(&app);
        speedLog->setInterval(1000);
        QObject::connect(speedLog, &QTimer::timeout, [&]() {
            logLine(QString("speed: %1 B/s  active=%2  total=%3")
                .arg(downloadManager.totalSpeed(), 0, 'f', 0)
                .arg(downloadManager.activeCount())
                .arg(downloadManager.totalCount()));
        });
        speedLog->start();
    }

    // 装配 MicrosoftAuth → AccountManager（QML 端在 AccountsPage 监听）
    // main.cpp 不需要直接 connect，避免 lambda 生命周期问题

    // 兼容旧接口
    // 兼容旧接口（Qt 6.4 不需要，已经用 setXxx 装配）
    // launcherManager.bindServices(&downloadManager, &versionManager, &accountManager);

    // Qt 6.5+ 有 loadFromModule，6.4 用 load(QUrl)
    logLine("about to loadFromModule NovaCraftLauncher/Main");
    {
        // 验证所有 context property 都成功 set
        QStringList keys = { "VersionManager", "MojangApi", "AccountManager",
                             "LauncherManager", "DownloadManager", "EasyTierManager" };
        for (const QString &k : keys) {
            QObject *v = engine.rootContext()->contextProperty(k).value<QObject*>();
            logLine(QString("  ctx[%1] = %2 (%3)")
                .arg(k, v ? v->metaObject()->className() : "NULL", QString::number(reinterpret_cast<quintptr>(v))));
        }
    }
    QObject::connect(&engine, &QQmlApplicationEngine::warnings,
                     [&](const QList<QQmlError> &warnings) {
        for (const QQmlError &e : warnings)
            logLine("QML WARN: " + e.toString());
    });
engine.loadFromModule("NovaCraftLauncher", "Main");
    logLine("loadFromModule returned, rootObjects count=" + QString::number(engine.rootObjects().size()));
    if (engine.rootObjects().isEmpty()) {
        logLine("FATAL: rootObjects empty, exiting with -1");
        return -1;
    }
    auto *root = engine.rootObjects().first();
    logLine("root object: " + QString::fromLatin1(root->metaObject()->className()));
    if (auto *w = qobject_cast<QWindow*>(root)) {
        // 居中显示，避免 frameless 窗口跑到屏幕外变成"中间一小点"
        if (auto *screen = QGuiApplication::primaryScreen()) {
            const QRect avail = screen->availableGeometry();
            const int cx = avail.x() + (avail.width()  - w->width())  / 2;
            const int cy = avail.y() + (avail.height() - w->height()) / 2;
            w->setX(cx);
            w->setY(cy);
            logLine(QString("  centered at (%1, %2) on screen %3x%4")
                .arg(cx).arg(cy).arg(avail.width()).arg(avail.height()));
        }
#ifdef Q_OS_WIN
        // Win11 系统圆角（DWM 接管，Qt 不需自己 mask）
        // 临时禁用 Mica（DWMWA_SYSTEMBACKDROP_TYPE），疑似拦截鼠标事件
        HWND hwnd = (HWND)w->winId();
        if (hwnd) {
            int corner = 2;   // DWMWA_WINDOW_CORNER_PREFERENCE::DWMWCP_ROUND
            DwmSetWindowAttribute(hwnd, 33, &corner, sizeof(corner));
            // Mica 关闭（之前 backdrop=2 让 Mica 接管，疑似拦截 mouse event）
            int backdrop = 1; // DWMWA_SYSTEMBACKDROP_TYPE::DWMSBT_NONE
            DwmSetWindowAttribute(hwnd, 38, &backdrop, sizeof(backdrop));
            logLine("  DWM: corner=round, backdrop=none (mica disabled)");
        }
#endif
        logLine(QString("  window visible=%1, width=%2, height=%3, x=%4, y=%5")
            .arg(w->isVisible() ? "true" : "false")
            .arg(w->width()).arg(w->height()).arg(w->x()).arg(w->y()));
        if (!w->isVisible()) {
            w->setVisible(true);
            logLine("  forced setVisible(true)");
        }
    } else {
        logLine("  root is NOT a QWindow (something's odd)");
    }
    (void)root;
    // 再等 2 秒，让 Loader 完成 + 页面跑完动画
    QTimer::singleShot(2000, [&]() {
        // 找 Loader（objectName 设为 pageLoader）
        QObject *loader = root->findChild<QObject*>("pageLoader");
        if (!loader) {
            logLine("Loader not found by objectName");
            return;
        }
        logLine(QString("Loader found: %1").arg(QString::fromLatin1(loader->metaObject()->className())));
        logLine(QString("  Loader pos: x=%1 y=%2 w=%3 h=%4")
            .arg(loader->property("x").toInt()).arg(loader->property("y").toInt())
            .arg(loader->property("width").toInt()).arg(loader->property("height").toInt()));
        QVariant itemVar = loader->property("item");
        if (!itemVar.isValid() || !itemVar.canConvert<QObject*>()) {
            logLine("  loader.item invalid");
            return;
        }
        QObject *item = itemVar.value<QObject*>();
        if (!item) {
            logLine("  loader.item is null");
            return;
        }
        logLine(QString("  Loader.item: %1, w=%2 h=%3 x=%4 y=%5 visible=%6 opacity=%7")
            .arg(QString::fromLatin1(item->metaObject()->className()))
            .arg(item->property("width").toInt())
            .arg(item->property("height").toInt())
            .arg(item->property("x").toInt())
            .arg(item->property("y").toInt())
            .arg(item->property("visible").toBool() ? "1" : "0")
            .arg(item->property("opacity").toDouble()));
        // 找 content Item
        QObject *content = item->findChild<QObject*>("content");
        if (content) {
            logLine(QString("  content: w=%1 h=%2 visible=%3 opacity=%4")
                .arg(content->property("width").toInt())
                .arg(content->property("height").toInt())
                .arg(content->property("visible").toBool() ? "1" : "0")
                .arg(content->property("opacity").toDouble()));
        } else {
            logLine("  content NOT FOUND");
        }
        // 找 ScrollView
        QObject *sv = nullptr;
        for (QObject *c : item->children()) {
            if (QString::fromLatin1(c->metaObject()->className()).contains("ScrollView")) {
                sv = c; break;
            }
        }
        if (sv) {
            logLine(QString("  ScrollView: w=%1 h=%2")
                .arg(sv->property("width").toInt())
                .arg(sv->property("height").toInt()));
        } else {
            logLine("  ScrollView NOT FOUND");
        }
    });
    logLine("entering app.exec()");
    int rc = app.exec();
    logLine("app.exec() returned, rc=" + QString::number(rc));
    return rc;
}

#pragma once

#include <QObject>
#include <QString>
#include <QStringList>
#include <QVariantList>
#include <QDateTime>
#include <QList>
#include <QJsonObject>
#include <QProcess>

class MojangApi;
class AssetDownloader;
class JavaUtils;
class ProcessRunner;
class AccountManager;
class MicrosoftAuth;

class MojangApi;
class AssetDownloader;
class JavaUtils;
class ProcessRunner;
class AccountManager;

struct LocalVersion {
    QString id;
    QString directory; // 版本目录绝对路径
    QString mainClass;
    QStringList libraries;
    QDateTime releaseTime;
};

// 启动器核心：版本管理、下载、启动
class LauncherManager : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QList<QObject*> versions READ versionsAsObjects NOTIFY versionsChanged)
    Q_PROPERTY(QList<QObject*> news READ newsAsObjects NOTIFY newsChanged)
    Q_PROPERTY(QString currentVersionId READ currentVersionId WRITE setCurrentVersionId NOTIFY currentVersionIdChanged)
    Q_PROPERTY(QString currentUsername READ currentUsername WRITE setCurrentUsername NOTIFY currentUsernameChanged)
    Q_PROPERTY(QString jvmArgs READ jvmArgs WRITE setJvmArgs NOTIFY jvmArgsChanged)
    Q_PROPERTY(int memoryMB READ memoryMB WRITE setMemoryMB NOTIFY memoryMBChanged)
    Q_PROPERTY(bool gameRunning READ gameRunning NOTIFY gameRunningChanged)
    Q_PROPERTY(QString gameWindowTitle READ gameWindowTitle NOTIFY gameWindowTitleChanged)
    Q_PROPERTY(QString statusMessage READ statusMessage NOTIFY statusMessageChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QString gameRoot READ gameRoot WRITE setGameRoot NOTIFY gameRootChanged)
    Q_PROPERTY(QString javaPath READ javaPath WRITE setJavaPath NOTIFY javaPathChanged)
    Q_PROPERTY(int progress READ progress NOTIFY progressChanged)
    Q_PROPERTY(QString lastLaunch READ lastLaunch NOTIFY lastLaunchChanged)

public:
    explicit LauncherManager(QObject *parent = nullptr);
    void setMojangApi(MojangApi *api);
    void setAssetDownloader(AssetDownloader *d);
    void setJavaUtils(JavaUtils *j);
    void setAccountManager(AccountManager *a);
    void setMicrosoftAuth(MicrosoftAuth *a);

    QList<QObject*> versionsAsObjects() const { return m_qmlVersions; }
    QList<QObject*> newsAsObjects() const { return m_qmlNews; }
    QString currentVersionId() const { return m_currentVersionId; }
    QString currentUsername() const { return m_currentUsername; }
    QString jvmArgs() const { return m_jvmArgs; }
    int memoryMB() const { return m_memoryMB; }
    bool gameRunning() const { return m_gameRunning; }
    int progress() const { return m_progress; }
    QString lastLaunch() const { return m_lastLaunch; }
    QString gameWindowTitle() const { return m_gameWindowTitle; }
    QString statusMessage() const { return m_status; }
    bool busy() const { return m_busy; }
    QString gameRoot() const { return m_gameRoot; }
    QString javaPath() const { return m_javaPath; }

    void setCurrentVersionId(const QString &v);
    void setCurrentUsername(const QString &u);
    void setJvmArgs(const QString &s);
    void setMemoryMB(int m);
    void setGameRoot(const QString &r);
    void setJavaPath(const QString &p);

    Q_INVOKABLE void refreshLocal();
    Q_INVOKABLE void refreshNews();
    Q_INVOKABLE void installVersion(const QString &id);
    Q_INVOKABLE void launch();
    Q_INVOKABLE void stop();
    Q_INVOKABLE void downloadAssetsForVersion(const QString &id);
    Q_INVOKABLE QJsonObject readVersionJson(const QString &id) const;
    Q_INVOKABLE QString versionDirectory(const QString &id) const;
    Q_INVOKABLE QString versionsRoot() const;
    // 扫描本地 .minecraft，找出所有已装版本
    Q_INVOKABLE int scanLocalMinecraft();

signals:
    void versionsChanged();
    void newsChanged();
    void currentVersionIdChanged();
    void currentUsernameChanged();
    void jvmArgsChanged();
    void memoryMBChanged();
    void gameRunningChanged();
    void gameWindowTitleChanged();
    void statusMessageChanged();
    void busyChanged();
    void gameRootChanged();
    void javaPathChanged();
    void progressChanged();
    void lastLaunchChanged();
    void notify(const QString &m);
    void error(const QString &m);
    void logProgress(const QString &m);  // 单行日志进度（QML 显示）
    void gameStarted();
    void gameExited(int code);
    void logLine(const QString &line);
    // 扫描到一组本地 .minecraft 中已安装的版本
    void localVersionsScanned(const QStringList &ids, const QString &minecraftHome);

private:
    MojangApi       *m_api = nullptr;
    AssetDownloader *m_dl  = nullptr;
    JavaUtils       *m_java = nullptr;
    AccountManager  *m_accounts = nullptr;
    MicrosoftAuth   *m_msauth = nullptr;
    QProcess         m_game;
    bool m_gameRunning = false;
    QString m_currentVersionId = "1.20.4";
    QString m_currentUsername = "Player";
    QString m_jvmArgs = "-XX:+UnlockExperimentalVMOptions -XX:+UseG1GC";
    int m_memoryMB = 4096;
    QString m_gameRoot;
    QString m_javaPath;
    QString m_status = "就绪";
    QString m_gameWindowTitle;
    bool m_busy = false;
    int m_progress = 0;          // 0-100，资源下载/启动进度
    QString m_lastLaunch;        // 上次启动时间字符串（人类可读）
    QList<LocalVersion> m_localVersions;
    QList<QObject*> m_qmlVersions;
    QList<QObject*> m_qmlNews;
    QJsonObject m_cachedVersionJson;

    void setStatus(const QString &s);
    void setBusy(bool b);
    void setGameRunning(bool r);
    void setProgress(int p);
    // 确保 gameRoot 是标准的 .minecraft 结构（不存在就建）
    Q_INVOKABLE void ensureMinecraftStructure(const QString &root = QString());
    void scanLocalVersions();
    void onAssetBatchDone(int ok, int total, const QString &versionId);
    void buildClasspathAndLaunch(const QString &versionId);
};

#pragma once

#include <QObject>
#include <QProcess>
#include <QNetworkAccessManager>
#include <QJsonObject>
#include <QDir>
#include <QVector>
#include <QVariantList>
#include <QVariantMap>

// 单个本地服务端实例
struct ServerInstance {
    QString id;
    QString name;
    QString version;
    QString coreType;   // "vanilla" | "purpur"
    int     port = 25565;
    int     maxPlayers = 20;
    QString gameMode = "survival";
    QString difficulty = "normal";
    bool    pvp = true;
    QString motd = "Nova Craft Server";
    QString dir;            // 储存目录（默认 <appDir>/server/<名>/）
    bool    eulaAccepted = false;
    bool    ready = false;  // 核心(server.jar)是否已下载
};

class ServerController : public QObject
{
    Q_OBJECT

    // 选中实例的标量配置（读写都作用于当前选中实例）
    Q_PROPERTY(QString     status       READ status       NOTIFY statusChanged)
    Q_PROPERTY(bool        running      READ running      NOTIFY runningChanged)
    Q_PROPERTY(QStringList logLines     READ logLines     NOTIFY logLinesChanged)
    Q_PROPERTY(bool        eulaAccepted READ eulaAccepted NOTIFY eulaAcceptedChanged)
    Q_PROPERTY(QString     serverVersion READ serverVersion WRITE setServerVersion NOTIFY serverVersionChanged)
    Q_PROPERTY(int         serverPort    READ serverPort    WRITE setServerPort    NOTIFY serverPortChanged)
    Q_PROPERTY(int         maxPlayers    READ maxPlayers    WRITE setMaxPlayers    NOTIFY maxPlayersChanged)
    Q_PROPERTY(QString     gameMode      READ gameMode      WRITE setGameMode      NOTIFY gameModeChanged)
    Q_PROPERTY(QString     difficulty    READ difficulty    WRITE setDifficulty    NOTIFY difficultyChanged)
    Q_PROPERTY(bool        pvp           READ pvp           WRITE setPvp           NOTIFY pvpChanged)
    Q_PROPERTY(QString     motd          READ motd          WRITE setMotd          NOTIFY motdChanged)
    Q_PROPERTY(QString     javaPath      READ javaPath      WRITE setJavaPath      NOTIFY javaPathChanged)

    // 在线版本清单（自动获取，失败回退内置列表）
    Q_PROPERTY(QStringList serverVersions READ serverVersions NOTIFY serverVersionsChanged)
    Q_PROPERTY(bool        versionsBusy   READ versionsBusy   NOTIFY versionsBusyChanged)

    // 多实例
    Q_PROPERTY(QVariantList instances   READ instances   NOTIFY instancesChanged)
    Q_PROPERTY(QString       selectedId READ selectedId NOTIFY selectedChanged)
    Q_PROPERTY(QString       selectedName READ selectedName NOTIFY selectedChanged)
    Q_PROPERTY(QString       selectedVersion READ selectedVersion NOTIFY selectedChanged)
    Q_PROPERTY(QString       selectedCoreType READ selectedCoreType NOTIFY selectedChanged)
    Q_PROPERTY(QString       selectedDir READ selectedDir NOTIFY selectedChanged)
    Q_PROPERTY(bool          selectedReady READ selectedReady NOTIFY selectedChanged)

public:
    explicit ServerController(QObject *parent = nullptr);
    ~ServerController();

    // 路径
    QString appDir() const;
    QString serverRoot() const;                  // <appDir>/server
    Q_INVOKABLE QString defaultDirFor(const QString &name) const;

    // 实例管理
    QVariantList instances() const { return m_qmlInstances; }
    QString selectedId()   const { return m_selectedId; }
    QString selectedName() const;
    QString selectedVersion() const;
    QString selectedCoreType() const;
    QString selectedDir() const { return m_serverDir; }
    bool    selectedReady() const { return m_ready; }

    Q_INVOKABLE void addInstance(const QString &name,
                                 const QString &version,
                                 const QString &coreType);
    Q_INVOKABLE void removeInstance(const QString &id);
    Q_INVOKABLE void selectInstance(const QString &id);
    Q_INVOKABLE void setInstanceDir(const QString &id, const QString &dir);
    Q_INVOKABLE void downloadCore();             // 为选中实例下载核心

    // 兼容旧属性
    QString status() const { return m_status; }
    bool    running() const { return m_proc.state() != QProcess::NotRunning; }
    QStringList logLines() const { return m_logLines; }
    bool    eulaAccepted() const { return m_eulaAccepted; }
    QString serverVersion() const { return cur("version").toString(); }
    int     serverPort()    const { return cur("port").toInt(); }
    int     maxPlayers()    const { return cur("maxPlayers").toInt(); }
    QString gameMode()      const { return cur("gameMode").toString(); }
    QString difficulty()    const { return cur("difficulty").toString(); }
    bool    pvp()           const { return cur("pvp").toBool(); }
    QString motd()          const { return cur("motd").toString(); }
    QString javaPath()      const { return m_javaPath; }

    void setServerVersion(const QString &v);
    void setServerPort(int v);
    void setMaxPlayers(int v);
    void setGameMode(const QString &v);
    void setDifficulty(const QString &v);
    void setPvp(bool v);
    void setMotd(const QString &v);
    void setJavaPath(const QString &v);

    // 在线版本清单
    QStringList serverVersions() const { return m_serverVersions; }
    bool        versionsBusy()   const { return m_serverVersionsBusy; }
    Q_INVOKABLE void fetchServerVersions();   // 从 Mojang 清单自动获取可用服务端版本

    Q_INVOKABLE void acceptEula();
    Q_INVOKABLE void start();
    Q_INVOKABLE void stop();
    Q_INVOKABLE void sendCommand(const QString &cmd);
    Q_INVOKABLE void setCoreType(const QString &v);   // 切换核心并重新下载

    // 插件安装：把 jar 下载到某实例的 plugins/（fabric 用 mods/）
    Q_INVOKABLE bool installPlugin(const QString &instanceId,
                                   const QString &name,
                                   const QString &downloadUrl);

signals:
    void statusChanged();
    void runningChanged();
    void logLinesChanged();
    void eulaAcceptedChanged();
    void serverVersionChanged();
    void serverPortChanged();
    void maxPlayersChanged();
    void gameModeChanged();
    void difficultyChanged();
    void pvpChanged();
    void motdChanged();
    void javaPathChanged();
    void serverVersionsChanged();
    void versionsBusyChanged();
    void instancesChanged();
    void selectedChanged();
    void error(const QString &msg);
    void notify(const QString &msg);
    void progress(const QString &msg);

private:
    ServerInstance *findInstance(const QString &id);
    const ServerInstance *findInstance(const QString &id) const;
    QVariant cur(const QString &field) const;    // 读选中实例字段
    void loadInstances();
    void saveInstances();
    void applyInstanceToCurrent(ServerInstance *inst);   // 同步 m_serverDir/jar/eula/ready
    void refreshQmlInstances();
    void refreshSelectedReady();
    void appendLog(const QString &line);
    void writeServerProperties();
    void writeStartScripts();
    void syncInstanceFromCurrent();              // 把内存状态写回选中实例

    void downloadVanilla();
    void downloadPurpur();
    void downloadJar(const QUrl &url, const QString &label,
                     bool allowFallback, const QUrl &fallbackUrl);
    void fetchServerDownload(const QString &verJsonUrl);

    QNetworkAccessManager m_nam;
    QProcess m_proc;
    QString  m_status;
    QStringList m_logLines;
    QString  m_serverDir;
    QString  m_serverJar;
    bool     m_eulaAccepted = false;
    bool     m_ready = false;
    QString  m_javaPath;
    QString  m_pendingMojangUrl;

    QStringList m_serverVersions;     // 在线版本清单（release 版，新→旧）
    bool        m_serverVersionsBusy = false;

    QVector<ServerInstance> m_instances;
    QVariantList m_qmlInstances;
    QString m_selectedId;
};

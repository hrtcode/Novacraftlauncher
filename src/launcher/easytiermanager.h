#pragma once

#include <QObject>
#include <QString>
#include <QStringList>
#include <QDateTime>
#include <QList>
#include <QProcess>
#include <QTimer>

// EasyTier 联机管理器：负责 easytier-core 进程的启停、配置生成、状态解析。
// CLI 参考：
//   easytier-core --network-name <n> --network-secret <s> --ipv4 <ip> --peers tcp://host:11010
//   easytier-cli  node
//   easytier-cli  peer
class EasyTierPeer : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString ipv4        READ ipv4        NOTIFY changed)
    Q_PROPERTY(QString hostname    READ hostname    NOTIFY changed)
    Q_PROPERTY(QString tunnel      READ tunnel      NOTIFY changed)
    Q_PROPERTY(QString nat         READ nat         NOTIFY changed)
    Q_PROPERTY(double  cost        READ cost        NOTIFY changed)
    Q_PROPERTY(double  latencyMs   READ latencyMs   NOTIFY changed)
    Q_PROPERTY(double  loss        READ loss        NOTIFY changed)
    Q_PROPERTY(bool    isLocal     READ isLocal     NOTIFY changed)

public:
    explicit EasyTierPeer(QObject *parent = nullptr) : QObject(parent) {}
    QString ipv4() const { return m_ipv4; }
    QString hostname() const { return m_hostname; }
    QString tunnel() const { return m_tunnel; }
    QString nat() const { return m_nat; }
    double  cost() const { return m_cost; }
    double  latencyMs() const { return m_lat; }
    double  loss() const { return m_loss; }
    bool    isLocal() const { return m_isLocal; }

    void setIpv4(const QString &v)       { m_ipv4 = v; emit changed(); }
    void setHostname(const QString &v)   { m_hostname = v; emit changed(); }
    void setTunnel(const QString &v)     { m_tunnel = v; emit changed(); }
    void setNat(const QString &v)        { m_nat = v; emit changed(); }
    void setCost(double v)               { m_cost = v; emit changed(); }
    void setLatencyMs(double v)          { m_lat = v; emit changed(); }
    void setLoss(double v)               { m_loss = v; emit changed(); }
    void setLocal(bool v)                { m_isLocal = v; emit changed(); }

signals:
    void changed();

private:
    QString m_ipv4, m_hostname, m_tunnel, m_nat;
    double  m_cost = 0, m_lat = 0, m_loss = 0;
    bool    m_isLocal = false;
};

class EasyTierManager : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool running READ running NOTIFY runningChanged)
    Q_PROPERTY(QString networkName READ networkName WRITE setNetworkName NOTIFY networkChanged)
    Q_PROPERTY(QString networkSecret READ networkSecret WRITE setNetworkSecret NOTIFY networkChanged)
    Q_PROPERTY(QString localVirtualIp READ localVirtualIp NOTIFY peersChanged)
    Q_PROPERTY(QStringList peerServers READ peerServers WRITE setPeerServers NOTIFY networkChanged)
    Q_PROPERTY(QString status READ status NOTIFY statusChanged)
    Q_PROPERTY(QString logText READ logText NOTIFY logTextChanged)
    Q_PROPERTY(QList<QObject*> peers READ peersAsObjects NOTIFY peersChanged)
    Q_PROPERTY(QStringList logLines READ logLines NOTIFY logTextChanged)
    Q_PROPERTY(bool adminRequired READ adminRequired NOTIFY adminRequiredChanged)
    Q_PROPERTY(QString easytierPath READ easytierPath WRITE setEasytierPath NOTIFY easytierPathChanged)

public:
    explicit EasyTierManager(QObject *parent = nullptr);
    ~EasyTierManager() override;

    bool running() const { return m_proc.state() != QProcess::NotRunning; }
    QString networkName() const { return m_networkName; }
    QString networkSecret() const { return m_networkSecret; }
    QString localVirtualIp() const { return m_localIp; }
    QStringList peerServers() const { return m_peerServers; }
    QString status() const { return m_status; }
    QString logText() const { return m_logBuf; }
    QStringList logLines() const { return m_logLines; }
    QList<QObject*> peersAsObjects() const { return m_qmlPeers; }
    bool adminRequired() const { return m_adminRequired; }
    QString easytierPath() const { return m_easytierPath; }
    void setNetworkName(const QString &v);
    void setNetworkSecret(const QString &v);
    void setPeerServers(const QStringList &v);
    void setEasytierPath(const QString &v);

    // QML 调用
    Q_INVOKABLE void start();
    Q_INVOKABLE void stop();
    Q_INVOKABLE void refreshPeers();
    Q_INVOKABLE void generateRoomCode();   // 生成一个随机网络密钥
    Q_INVOKABLE QString lastRoomCode() const { return m_roomCode; }
    Q_INVOKABLE void detectEasytier();
    Q_INVOKABLE bool isInstalled() const;
    Q_INVOKABLE QString connectionString() const;   // 分享给好友的字符串

signals:
    void runningChanged();
    void networkChanged();
    void peersChanged();
    void statusChanged();
    void logTextChanged();
    void easytierPathChanged();
    void adminRequiredChanged();
    void notify(const QString &message);
    void error(const QString &message);

private:
    void appendLog(const QString &line);
    void setStatus(const QString &s);
    void clearPeers();
    void parseNodeInfo(const QString &text);
    void parsePeerInfo(const QString &text);
    void runCliCommand(const QString &sub, std::function<void(const QString&)> onResult);
    void setAdminRequired(bool v);
    void ensureEasytier();
    void loadSettings();
    void saveSettings();

    QProcess m_proc;
    QTimer   m_refreshTimer;
    QString  m_networkName;
    QString  m_networkSecret;
    QStringList m_peerServers;
    QString  m_localIp;
    QString  m_status = QStringLiteral("未连接");
    QString  m_logBuf;
    QStringList m_logLines;
    QString  m_easytierPath;
    QString  m_easytierCliPath;
    bool     m_adminRequired = true;
    QList<EasyTierPeer*> m_peers;        // owned
    QList<QObject*> m_qmlPeers;
    QString  m_roomCode;
};

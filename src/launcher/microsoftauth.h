#pragma once

#include <QObject>
#include <QString>
#include <QStringList>
#include <QDateTime>
#include <QNetworkAccessManager>
#include <QTimer>

// Microsoft OAuth 设备码流 + Xbox Live + XSTS + Minecraft
//   1) POST /consumers/oauth2/v2.0/devicecode  →  user_code + device_code + verification_uri
//   2) 用户在浏览器打开 verification_uri 输入 user_code
//   3) POST /consumers/oauth2/v2.0/token        →  ms_access_token + refresh_token
//   4) POST /user/authenticate                  (Xbox Live) → xbl_token
//   5) POST /xsts/authorize                     → xsts_token + uhs
//   6) POST /minecraftServices/launcher/login   → mc_access_token
//   7) GET  /minecraftServices/minecraft/profile → uuid + username
//
// Yggdrasil 鉴权（LittleSkin 等第三方 authserver）：
//   1) POST /authserver/authenticate → accessToken + selectedProfile
//   2) 之后 /sessionserver/session/minecraft/join 用于进服
class MicrosoftAuth : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QString status READ status NOTIFY statusChanged)
    Q_PROPERTY(QString userCode READ userCode NOTIFY userCodeChanged)
    Q_PROPERTY(QString verificationUri READ verificationUri NOTIFY verificationUriChanged)
    Q_PROPERTY(QString yggdrasilServer READ yggdrasilServer WRITE setYggdrasilServer NOTIFY yggdrasilServerChanged)
    Q_PROPERTY(QString clientId READ clientId WRITE setClientId NOTIFY clientIdChanged)

public:
    explicit MicrosoftAuth(QObject *parent = nullptr);
    ~MicrosoftAuth() override;
    QString m_msAccessToken;
    QString m_msRefreshToken;

    bool busy() const { return m_busy; }
    QString status() const { return m_status; }
    QString userCode() const { return m_userCode; }
    QString verificationUri() const { return m_verificationUri; }
    QString yggdrasilServer() const { return m_yggServer; }
    QString clientId() const { return m_clientId; }
    void setYggdrasilServer(const QString &u);
    void setClientId(const QString &c);

    // Microsoft 设备码流
    Q_INVOKABLE void startMicrosoftLogin();
    Q_INVOKABLE void cancelMicrosoftLogin();
    Q_INVOKABLE void copyVerificationUri() const;
    // 用 RefreshToken 静默重连（启动时自动调，不打扰用户）
    Q_INVOKABLE void silentRefresh();
    Q_INVOKABLE void clearRefreshToken();
    Q_INVOKABLE QString savedRefreshToken() const;

    // Yggdrasil 登录
    Q_INVOKABLE void loginYggdrasil(const QString &username, const QString &password);
    Q_INVOKABLE void registerYggdrasil(const QString &username, const QString &password,
                                        const QString &email);

signals:
    void busyChanged();
    void statusChanged();
    void userCodeChanged();
    void verificationUriChanged();
    void yggdrasilServerChanged();
    void clientIdChanged();
    void notify(const QString &m);
    void error(const QString &m);
    // 成功：返回 username, uuid, accessToken
    void microsoftAccountReady(const QString &username, const QString &uuid, const QString &accessToken);
    void yggdrasilAccountReady(const QString &username, const QString &uuid, const QString &accessToken);

private:
    QNetworkAccessManager m_nam;
    QTimer m_pollTimer;
    bool m_busy = false;
    QString m_status;
    QString m_userCode;
    QString m_verificationUri;
    QString m_deviceCode;
    int m_pollInterval = 5;
    QDateTime m_deviceExpiresAt;

    QString m_clientId;   // 留空，强制用户去 portal.azure.com 自己注册
    QString m_yggServer = "https://littleskin.cn/api/yggdrasil";
    QString m_clientToken;

    void setBusy(bool b);
    void setStatus(const QString &s);
    void pollForToken();
    void startPolling();
    void step1_RequestDeviceCode();
    void step3_XboxLiveAuth(const QString &msAccessToken);
    void step4_XstsAuth(const QString &xblToken);
    void step5_MinecraftAuth(const QString &xstsToken, const QString &uhs);
    void step5b_VerifyOwnership(const QString &mcAccessToken);
    void step6_MinecraftProfile(const QString &mcAccessToken);
    void doYggdrasilAuthenticate(const QString &u, const QString &p);
    void doYggdrasilRegister(const QString &u, const QString &p, const QString &e);
    void loadSettings();
    void saveSettings();
};

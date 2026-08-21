#include "microsoftauth.h"

#include <QNetworkRequest>
#include <QNetworkReply>
#include <QUrlQuery>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QDateTime>
#include <QSettings>
#include <QGuiApplication>
#include <QClipboard>
#include <QRandomGenerator>
#include <QDebug>

namespace {
QString randUuid() {
    auto *r = QRandomGenerator::global();
    return QString("%1-%2-%3-%4-%5")
            .arg(r->bounded(0x10000000), 8, 16, QChar('0'))
            .arg(r->bounded(0x10000), 4, 16, QChar('0'))
            .arg(r->bounded(0x10000), 4, 16, QChar('0'))
            .arg(r->bounded(0x10000), 4, 16, QChar('0'))
            .arg(r->bounded(0x1000000000000ULL), 12, 16, QChar('0'));
}
}

MicrosoftAuth::MicrosoftAuth(QObject *parent) : QObject(parent)
{
    m_pollTimer.setInterval(5000);
    connect(&m_pollTimer, &QTimer::timeout, this, &MicrosoftAuth::pollForToken);
    QSettings s("NovaCraft", "NovaCraftLauncher");
    m_yggServer = s.value("yggdrasil.server", m_yggServer).toString();
    // 优先顺序：环境变量 > 用户保存的 clientId
    // 注：从 2024 年起，微软 Azure 已经把所有公开的 clientId
    // (PCL2 / HMCL / BakaXL / wiki.vg 上的 XBoxApp) 全部从租户里删了，
    // 任何 multi-tenant public client 调 device code 都会返回 AADSTS700016。
    // 所以这里不再硬塞 fallback——必须让用户自己去 portal.azure.com 注册。
    const QString envId = qEnvironmentVariable("NCL_MS_CLIENT_ID");
    m_clientId = !envId.isEmpty() ? envId
                : s.value("microsoft.clientId").toString();
    m_clientToken = randUuid();
    loadSettings();
}

void MicrosoftAuth::loadSettings()
{
    QSettings s("NovaCraft", "NovaCraftLauncher");
    m_msAccessToken  = s.value("microsoft.accessToken").toString();
    m_msRefreshToken = s.value("microsoft.refreshToken").toString();
}

void MicrosoftAuth::saveSettings()
{
    QSettings s("NovaCraft", "NovaCraftLauncher");
    s.setValue("microsoft.accessToken", m_msAccessToken);
    s.setValue("microsoft.refreshToken", m_msRefreshToken);
}

QString MicrosoftAuth::savedRefreshToken() const
{
    QSettings s("NovaCraft", "NovaCraftLauncher");
    return s.value("microsoft.refreshToken").toString();
}

void MicrosoftAuth::clearRefreshToken()
{
    m_msAccessToken.clear();
    m_msRefreshToken.clear();
    QSettings s("NovaCraft", "NovaCraftLauncher");
    s.remove("microsoft.accessToken");
    s.remove("microsoft.refreshToken");
}

MicrosoftAuth::~MicrosoftAuth() = default;

void MicrosoftAuth::setBusy(bool b)
{
    if (m_busy == b) return;
    m_busy = b;
    emit busyChanged();
}

void MicrosoftAuth::setStatus(const QString &s)
{
    if (m_status == s) return;
    m_status = s;
    emit statusChanged();
}

void MicrosoftAuth::setYggdrasilServer(const QString &u)
{
    if (m_yggServer == u) return;
    m_yggServer = u.trimmed();
    while (m_yggServer.endsWith('/')) m_yggServer.chop(1);
    QSettings s("NovaCraft", "NovaCraftLauncher");
    s.setValue("yggdrasil.server", m_yggServer);
    emit yggdrasilServerChanged();
}

void MicrosoftAuth::setClientId(const QString &c)
{
    if (m_clientId == c) return;
    m_clientId = c;
    QSettings s("NovaCraft", "NovaCraftLauncher");
    s.setValue("microsoft.clientId", c);
    emit clientIdChanged();
}

void MicrosoftAuth::startMicrosoftLogin()
{
    if (m_busy) return;
    if (m_clientId.isEmpty()) {
        emit error(
            "尚未配置 Microsoft Client ID。\n"
            "请按以下步骤获取：\n"
            "  1. 打开 https://portal.azure.com/  →  Azure Active Directory  →  应用注册  →  新注册\n"
            "  2. 名称随便起，受支持账户类型选「任何组织目录(任何 Azure AD 目录 - 多租户)中的帐户」\n"
            "  3. 重定向 URI 选「公共客户端/原生(移动和桌面)」，URL 填 http://localhost\n"
            "  4. 注册后把「应用程序(客户端) ID」复制到下方 Microsoft Client ID 输入框\n"
            "  5. 点击「Microsoft 正版登录」重试");
        setStatus("未配置 Client ID");
        return;
    }
    setBusy(true);
    setStatus("正在申请设备码...");
    step1_RequestDeviceCode();
}

void MicrosoftAuth::cancelMicrosoftLogin()
{
    m_pollTimer.stop();
    setBusy(false);
    setStatus("已取消");
}

void MicrosoftAuth::copyVerificationUri() const
{
    QGuiApplication::clipboard()->setText(m_verificationUri);
}

void MicrosoftAuth::silentRefresh()
{
    // 参考 PCL2 ModLaunch.vb MsLoginStep1Refresh：
    //   POST login.live.com/oauth20_token.srf
    //   grant_type=refresh_token&refresh_token=...&client_id=...
    if (m_msRefreshToken.isEmpty()) return;
    if (m_busy) return;
    setBusy(true);
    setStatus("正在刷新 Microsoft 令牌...");

    QUrl url("https://login.live.com/oauth20_token.srf");
    QNetworkRequest req{url};
    req.setHeader(QNetworkRequest::ContentTypeHeader, "application/x-www-form-urlencoded");
    req.setRawHeader("User-Agent", "NovaCraft/1.0");
    req.setRawHeader("Accept-Language", "en-US,en;q=0.5");
    req.setRawHeader("X-Requested-With", "XMLHttpRequest");

    const QByteArray body = QString(
        "client_id=%1&refresh_token=%2&grant_type=refresh_token&scope=XBoxLive.signin%%20offline_access")
        .arg(QString(QUrl::toPercentEncoding(m_clientId)).replace("+", "%20"),
             QString(QUrl::toPercentEncoding(m_msRefreshToken)).replace("+", "%20"))
        .toUtf8();

    auto *reply = m_nam.post(req, body);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        if (reply->error() != QNetworkReply::NoError) {
            setBusy(false);
            emit error(QStringLiteral("RefreshToken 刷新失败：%1").arg(reply->errorString()));
            setStatus("刷新失败");
            return;
        }
        const QByteArray data = reply->readAll();
        const QJsonObject o = QJsonDocument::fromJson(data).object();
        if (o.contains("error")) {
            const QString err = o.value("error").toString();
            const QString dataStr = QString::fromUtf8(data);
            // PCL2 的错误处理：must sign in again / expired / invalid → 跳出 Relogin
            if (dataStr.contains("must sign in again", Qt::CaseInsensitive) ||
                dataStr.contains("password expired", Qt::CaseInsensitive) ||
                dataStr.contains("is not valid", Qt::CaseInsensitive) ||
                dataStr.contains("expired", Qt::CaseInsensitive)) {
                setBusy(false);
                emit error("RefreshToken 已过期，请重新登录");
                m_msAccessToken.clear();
                m_msRefreshToken.clear();
                return;
            }
            if (dataStr.contains("service abuse", Qt::CaseInsensitive)) {
                setBusy(false);
                emit error("该账号已被微软封禁，无法登录");
                return;
            }
            setBusy(false);
            emit error(QStringLiteral("RefreshToken：%1").arg(err));
            return;
        }
        m_msAccessToken  = o.value("access_token").toString();
        m_msRefreshToken = o.value("refresh_token").toString();
        saveSettings();
        setStatus("正在通过 Xbox Live 验证...");
        step3_XboxLiveAuth(m_msAccessToken);
    });
}

void MicrosoftAuth::step1_RequestDeviceCode()
{
    QUrl url("https://login.microsoftonline.com/consumers/oauth2/v2.0/devicecode");
    QNetworkRequest req{url};
    req.setHeader(QNetworkRequest::ContentTypeHeader, "application/x-www-form-urlencoded");
    req.setRawHeader("User-Agent", "NovaCraft/1.0");

    QUrlQuery form;
    form.addQueryItem("client_id", m_clientId);
    form.addQueryItem("scope", "XboxLive.signin offline_access");
    const QByteArray body = form.toString(QUrl::FullyEncoded).toUtf8();

    auto *reply = m_nam.post(req, body);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        if (reply->error() != QNetworkReply::NoError) {
            setBusy(false);
            const QString detail = QStringLiteral("网络错误: %1\nURL: login.microsoftonline.com\nClientId: %2")
                                       .arg(reply->errorString(), m_clientId);
            emit error(detail);
            setStatus("申请设备码失败（网络问题）");
            return;
        }
        const QByteArray body = reply->readAll();
        const QJsonObject o = QJsonDocument::fromJson(body).object();
        if (o.contains("error")) {
            // 详细错误：error / error_description / error_codes
            const QString err = o.value("error").toString();
            const QString desc = o.value("error_description").toString();
            const QVariant codes = o.value("error_codes");
            setBusy(false);
            // 几个常见错误友好提示
            QString friendly = desc;
            if (err == "invalid_client") {
                friendly = QStringLiteral("Client ID 无效（%1）。\n"
                            "请去 https://portal.azure.com 注册一个 Native app，"
                            "把「应用程序(客户端) ID」填到下方 Microsoft Client ID 输入框。")
                            .arg(m_clientId);
            } else if (err == "unauthorized_client") {
                // AADSTS700016 = Application with identifier X was not found in the directory
                // 2024 年后微软把所有公开 clientId 都从 multi-tenant 目录里删了
                const QString aadCode = codes.toList().value(0).toString();
                friendly = QStringLiteral(
                            "Client ID %1 已被微软 Azure 拒绝（错误 %2）。\n"
                            "这通常意味着：\n"
                            "  • 你填的 Client ID 拼错了\n"
                            "  • 或者该应用未在「任何组织目录(多租户)」注册\n"
                            "  • 或者该应用已被微软删除（如 PCL2 / HMCL 等历史公开 clientId 已全部失效）\n"
                            "请去 https://portal.azure.com 注册一个自己的应用，把 client_id 填到下方。")
                            .arg(m_clientId, aadCode.isEmpty() ? err : aadCode);
            } else if (err == "expired_token") {
                friendly = "设备码已过期，请重试";
            } else if (err == "authorization_pending") {
                friendly = "请在浏览器中完成登录";
            } else if (err == "access_denied") {
                friendly = "用户拒绝授权";
            } else {
                // 兜底：把 AAD 错误码也带上
                const QString aad = codes.toList().value(0).toString();
                friendly = desc + (aad.isEmpty() ? QString() : QString("\nAAD: ") + aad);
            }
            emit error(QStringLiteral("Microsoft 登录失败：%1\n%2\nClientId: %3")
                       .arg(err, friendly, m_clientId));
            setStatus(QStringLiteral("登录失败：%1").arg(friendly.left(40)));
            return;
        }
        m_deviceCode     = o.value("device_code").toString();
        m_userCode       = o.value("user_code").toString();
        m_verificationUri = o.value("verification_uri").toString("https://microsoft.com/devicelogin");
        m_pollInterval   = o.value("interval").toInt(5);
        const int expires = o.value("expires_in").toInt(900);
        m_deviceExpiresAt = QDateTime::currentDateTime().addSecs(expires);
        emit userCodeChanged();
        emit verificationUriChanged();
        setStatus(QStringLiteral("请打开 %1 输入 %2").arg(m_verificationUri, m_userCode));
        emit notify(QStringLiteral("设备码：%1").arg(m_userCode));
        startPolling();
    });
}

void MicrosoftAuth::startPolling()
{
    m_pollTimer.setInterval(m_pollInterval * 1000);
    m_pollTimer.start();
}

void MicrosoftAuth::pollForToken()
{
    if (QDateTime::currentDateTime() > m_deviceExpiresAt) {
        m_pollTimer.stop();
        setBusy(false);
        emit error("设备码已过期，请重试");
        setStatus("设备码已过期");
        return;
    }
    QUrl url("https://login.microsoftonline.com/consumers/oauth2/v2.0/token");
    QNetworkRequest req{url};
    req.setHeader(QNetworkRequest::ContentTypeHeader, "application/x-www-form-urlencoded");
    req.setRawHeader("User-Agent", "NovaCraft/1.0");
    QUrlQuery form;
    form.addQueryItem("grant_type", "urn:ietf:params:oauth:grant-type:device_code");
    form.addQueryItem("client_id", m_clientId);
    form.addQueryItem("device_code", m_deviceCode);
    auto *reply = m_nam.post(req, form.toString(QUrl::FullyEncoded).toUtf8());
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        const QJsonObject o = QJsonDocument::fromJson(reply->readAll()).object();
        if (o.contains("access_token")) {
            m_pollTimer.stop();
            m_msAccessToken  = o.value("access_token").toString();
            m_msRefreshToken = o.value("refresh_token").toString();
            saveSettings();
            setStatus("正在通过 Xbox Live 验证...");
            step3_XboxLiveAuth(m_msAccessToken);
        } else {
            const QString err = o.value("error").toString();
            if (err == "authorization_pending") {
                return; // 还在等
            }
            if (err == "slow_down") {
                m_pollTimer.setInterval(m_pollTimer.interval() + 5000);
                return;
            }
            m_pollTimer.stop();
            setBusy(false);
            emit error(QStringLiteral("Microsoft: %1").arg(o.value("error_description").toString(err)));
            setStatus("登录失败");
        }
    });
}

void MicrosoftAuth::step3_XboxLiveAuth(const QString &msAccessToken)
{
    // 参考 PCL2 ModLaunch.vb MsLoginStep2：
    //   AuthMethod 必须是 "RPS"（不是 RPC）
    //   RpsTicket 格式：d=<accessToken>（如果 accessToken 已经以 d= 开头则不重复加）
    QUrl url("https://user.auth.xboxlive.com/user/authenticate");
    QNetworkRequest req{url};
    req.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    req.setRawHeader("User-Agent", "NovaCraft/1.0");
    req.setRawHeader("Accept", "application/json");

    const QString rpsTicket = msAccessToken.startsWith("d=")
            ? msAccessToken
            : "d=" + msAccessToken;

    QJsonObject props;
    props["AuthMethod"] = "RPS";
    props["SiteName"]   = "user.auth.xboxlive.com";
    props["RpsTicket"]  = rpsTicket;

    QJsonObject body;
    body["Properties"] = props;
    body["RelyingParty"] = "http://auth.xboxlive.com";
    body["TokenType"]    = "JWT";

    const QByteArray data = QJsonDocument(body).toJson(QJsonDocument::Compact);
    auto *reply = m_nam.post(req, data);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        if (reply->error() != QNetworkReply::NoError) {
            setBusy(false);
            emit error(QStringLiteral("Xbox Live 失败：%1").arg(reply->errorString()));
            return;
        }
        const QJsonObject o = QJsonDocument::fromJson(reply->readAll()).object();
        const QString xblToken = o.value("Token").toString();
        if (xblToken.isEmpty()) {
            setBusy(false);
            emit error("Xbox Live 返回空 Token");
            return;
        }
        setStatus("正在通过 XSTS 验证...");
        step4_XstsAuth(xblToken);
    });
}

void MicrosoftAuth::step4_XstsAuth(const QString &xblToken)
{
    // 参考 PCL2 ModLaunch.vb MsLoginStep3
    QUrl url("https://xsts.auth.xboxlive.com/xsts/authorize");
    QNetworkRequest req{url};
    req.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    req.setRawHeader("User-Agent", "NovaCraft/1.0");
    req.setRawHeader("Accept", "application/json");

    // 注意 PCL2 这里 userTokens 直接传 XBLToken，不加 "d="
    QJsonObject props;
    props["SandboxId"]  = "RETAIL";
    QJsonArray userTokens;
    userTokens.append(xblToken);
    props["UserTokens"] = userTokens;

    QJsonObject body;
    body["Properties"]    = props;
    body["RelyingParty"]  = "rp://api.minecraftservices.com/";  // PCL2 是 rp:// 不是 rpc://
    body["TokenType"]     = "JWT";

    auto *reply = m_nam.post(req, QJsonDocument(body).toJson(QJsonDocument::Compact));
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        if (reply->error() != QNetworkReply::NoError) {
            setBusy(false);
            emit error(QStringLiteral("XSTS 失败：%1").arg(reply->errorString()));
            return;
        }
        const QJsonObject o = QJsonDocument::fromJson(reply->readAll()).object();
        if (o.value("XErr").toInt() != 0) {
            setBusy(false);
            const long long e = o.value("XErr").toVariant().toLongLong();
            QString msg = "XSTS 错误 " + QString::number(e);
            switch (e) {
                case 2148916227LL: msg = "该账号似乎已被微软封禁，无法登录"; break;
                case 2148916233LL: msg = "该微软账号没有 Xbox 账户，请在 signup.live.com 注册"; break;
                case 2148916235LL: msg = "你的网络所在的国家或地区无法登录微软账号，请使用加速器或 VPN"; break;
                case 2148916238LL: msg = "该账号年龄不足，请先修改出生日期（至少 18 岁）"; break;
            }
            emit error(msg);
            return;
        }
        const QString xsts = o.value("Token").toString();
        const QString uhs   = o.value("DisplayClaims").toObject()
                                .value("xui").toArray().first().toObject()
                                .value("uhs").toString();
        setStatus("正在获取 Minecraft 令牌...");
        step5_MinecraftAuth(xsts, uhs);
    });
}

void MicrosoftAuth::step5_MinecraftAuth(const QString &xstsToken, const QString &uhs)
{
    // 参考 PCL2 ModLaunch.vb MsLoginStep4：
    //   POST api.minecraftservices.com/authentication/login_with_xbox
    //   identity_token = "XBL3.0 x=<uhs>;<xsts>"
    QUrl url("https://api.minecraftservices.com/authentication/login_with_xbox");
    QNetworkRequest req{url};
    req.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    req.setRawHeader("User-Agent", "NovaCraft/1.0");
    req.setRawHeader("Accept", "application/json");

    QJsonObject body;
    body["identityToken"] = QStringLiteral("XBL3.0 x=%1;%2").arg(uhs, xstsToken);

    auto *reply = m_nam.post(req, QJsonDocument(body).toJson(QJsonDocument::Compact));
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        if (reply->error() != QNetworkReply::NoError) {
            const int code = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
            setBusy(false);
            if (code == 429) {
                emit error("登录尝试太过频繁，请等待几分钟后再试");
            } else if (code == 403) {
                emit error("当前 IP 的登录尝试异常。如果你使用了 VPN 或加速器，请关闭或更换节点后再试");
            } else if (code == 503) {
                emit error("Mojang 服务器出现问题，请稍后再试");
            } else {
                emit error(QStringLiteral("MC 令牌失败（HTTP %1）：%2").arg(code).arg(reply->errorString()));
            }
            return;
        }
        const QByteArray data = reply->readAll();
        const QJsonObject o = QJsonDocument::fromJson(data).object();
        const QString mcToken = o.value("access_token").toString();
        if (mcToken.isEmpty()) {
            setBusy(false);
            if (data.contains("ACCOUNT_SUSPENDED"))
                emit error("该账号似乎已被微软封禁，无法登录");
            else
                emit error("Minecraft access_token 为空（可能该账号未购买 Minecraft）");
            return;
        }
        // PCL2 第 5 步：验证账号是否真的持有 MC（不验证的话没买 MC 会在第 6 步才报错）
        step5b_VerifyOwnership(mcToken);
    });
}

void MicrosoftAuth::step5b_VerifyOwnership(const QString &mcAccessToken)
{
    // 参考 PCL2 ModLaunch.vb MsLoginStep5：
    //   GET api.minecraftservices.com/entitlements/mcstore
    //   Authorization: Bearer <mc_token>
    //   items 必须非空，否则没买 MC 或 XGP 已过期
    setStatus("正在验证 Minecraft 所有权...");
    QNetworkRequest req{QUrl("https://api.minecraftservices.com/entitlements/mcstore")};
    req.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    req.setRawHeader("User-Agent", "NovaCraft/1.0");
    req.setRawHeader("Authorization", QStringLiteral("Bearer %1").arg(mcAccessToken).toUtf8());
    auto *reply = m_nam.get(req);
    connect(reply, &QNetworkReply::finished, this, [this, reply, mcAccessToken]() {
        reply->deleteLater();
        if (reply->error() != QNetworkReply::NoError) {
            setBusy(false);
            emit error(QStringLiteral("所有权验证失败：%1").arg(reply->errorString()));
            setStatus("登录失败");
            return;
        }
        const QJsonObject o = QJsonDocument::fromJson(reply->readAll()).object();
        const QJsonArray items = o.value("items").toArray();
        if (items.isEmpty()) {
            setBusy(false);
            emit error("你尚未购买正版 Minecraft，或者 Xbox Game Pass 已到期");
            setStatus("登录失败");
            return;
        }
        setStatus("正在获取玩家档案...");
        step6_MinecraftProfile(mcAccessToken);
    });
}

void MicrosoftAuth::step6_MinecraftProfile(const QString &mcAccessToken)
{
    QUrl url("https://api.minecraftservices.com/minecraft/profile");
    QNetworkRequest req{url};
    req.setRawHeader("User-Agent", "NovaCraft/1.0");
    req.setRawHeader("Authorization", QStringLiteral("Bearer %1").arg(mcAccessToken).toUtf8());
    auto *reply = m_nam.get(req);
    connect(reply, &QNetworkReply::finished, this, [this, reply, mcAccessToken]() {
        reply->deleteLater();
        setBusy(false);
        if (reply->error() != QNetworkReply::NoError) {
            emit error(QStringLiteral("MC profile 失败：%1").arg(reply->errorString()));
            setStatus("登录失败");
            return;
        }
        const QJsonObject o = QJsonDocument::fromJson(reply->readAll()).object();
        const QString name = o.value("name").toString();
        const QString id   = o.value("id").toString();
        setStatus(QStringLiteral("✓ 已登录：%1").arg(name));
        emit notify(QStringLiteral("Microsoft 登录成功：%1").arg(name));
        emit microsoftAccountReady(name, id, mcAccessToken);
    });
}

// === Yggdrasil ===

void MicrosoftAuth::loginYggdrasil(const QString &u, const QString &p)
{
    if (m_busy) return;
    setBusy(true);
    setStatus("Yggdrasil 登录中...");
    doYggdrasilAuthenticate(u, p);
}

void MicrosoftAuth::doYggdrasilAuthenticate(const QString &u, const QString &p)
{
    if (m_clientToken.isEmpty()) m_clientToken = randUuid();

    QUrl url(m_yggServer + "/authserver/authenticate");
    QNetworkRequest req{url};
    req.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    req.setRawHeader("User-Agent", "NovaCraft/1.0");

    QJsonObject agent;
    agent["name"]    = "NovaCraft";
    agent["version"] = "3.0";

    QJsonObject body;
    body["agent"]       = agent;
    body["username"]    = u;
    body["password"]    = p;
    body["clientToken"] = m_clientToken;
    body["requestUser"] = true;

    auto *reply = m_nam.post(req, QJsonDocument(body).toJson(QJsonDocument::Compact));
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        if (reply->error() != QNetworkReply::NoError) {
            setBusy(false);
            emit error(QStringLiteral("Yggdrasil 网络错误：%1").arg(reply->errorString()));
            setStatus("登录失败");
            return;
        }
        const QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
        const QJsonObject o = doc.object();
        if (o.contains("error")) {
            setBusy(false);
            emit error(QStringLiteral("Yggdrasil：%1 (%2)")
                       .arg(o.value("errorMessage").toString())
                       .arg(o.value("error").toString()));
            setStatus("登录失败");
            return;
        }
        const QString token  = o.value("accessToken").toString();
        const QString client = o.value("clientToken").toString();
        if (client != m_clientToken) {
            // 服务器要求保存新的 clientToken
            m_clientToken = client;
            QSettings s("NovaCraft", "NovaCraftLauncher");
            s.setValue("yggdrasil.clientToken", m_clientToken);
        }
        const QJsonArray profiles = o.value("availableProfiles").toArray();
        if (profiles.isEmpty()) {
            setBusy(false);
            emit error("Yggdrasil 账号没有可用 profile");
            return;
        }
        const QJsonObject prof = profiles.first().toObject();
        const QString name = prof.value("name").toString();
        const QString id   = prof.value("id").toString();
        setStatus(QStringLiteral("✓ Yggdrasil 已登录：%1").arg(name));
        emit notify(QStringLiteral("Yggdrasil 登录成功：%1").arg(name));
        setBusy(false);
        emit yggdrasilAccountReady(name, id, token);
    });
}

void MicrosoftAuth::registerYggdrasil(const QString &u, const QString &p, const QString &e)
{
    if (m_busy) return;
    setBusy(true);
    setStatus("注册中...");
    doYggdrasilRegister(u, p, e);
}

void MicrosoftAuth::doYggdrasilRegister(const QString &u, const QString &p, const QString &e)
{
    QUrl url(m_yggServer + "/authserver/register");
    QNetworkRequest req{url};
    req.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    req.setRawHeader("User-Agent", "NovaCraft/1.0");
    QJsonObject body;
    body["username"]   = u;
    body["password"]   = p;
    if (!e.isEmpty()) body["email"] = e;
    auto *reply = m_nam.post(req, QJsonDocument(body).toJson(QJsonDocument::Compact));
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        setBusy(false);
        if (reply->error() != QNetworkReply::NoError) {
            emit error(reply->errorString());
            return;
        }
        const QJsonObject o = QJsonDocument::fromJson(reply->readAll()).object();
        if (o.contains("error")) {
            emit error(QStringLiteral("注册失败：%1").arg(o.value("errorMessage").toString()));
            return;
        }
        emit notify("注册成功，请登录");
        setStatus("✓ 已注册");
    });
}

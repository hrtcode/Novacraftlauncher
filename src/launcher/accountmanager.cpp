#include "accountmanager.h"

#include <QStandardPaths>
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonArray>
#include <QUuid>
#include <QDateTime>
#include <QRandomGenerator>
#include <QDebug>

namespace {
QString accountTypeToString(int t) {
    switch (t) {
        case AccountManager::Offline:    return QStringLiteral("offline");
        case AccountManager::Mojang:     return QStringLiteral("mojang");
        case AccountManager::Microsoft:  return QStringLiteral("microsoft");
        case AccountManager::ThirdParty: return QStringLiteral("thirdparty");
    }
    return QStringLiteral("offline");
}
int accountTypeFromString(const QString &s) {
    if (s == "mojang")     return AccountManager::Mojang;
    if (s == "microsoft")  return AccountManager::Microsoft;
    if (s == "thirdparty") return AccountManager::ThirdParty;
    return AccountManager::Offline;
}
}

AccountManager::AccountManager(QObject *parent)
    : QObject(parent)
{
    load();
    if (m_accounts.isEmpty()) {
        auto *a = new Account(this);
        a->setId(QUuid::createUuid().toString(QUuid::WithoutBraces));
        a->setUsername(QStringLiteral("Player"));
        a->setUuid(QUuid::createUuid().toString(QUuid::WithoutBraces));
        a->setType(Offline);
        a->addedAt = QDateTime::currentDateTime();
        a->setAvatarColor("#0a84ff");
        a->setActive(true);
        m_accounts.append(a);
        m_activeId = a->id();
        persist();
    }
    rebuildQmlCache();
}

QObject* AccountManager::currentAccount() const
{
    if (m_activeId.isEmpty()) return nullptr;
    for (auto *a : m_accounts) {
        if (a->id() == m_activeId) return a;
    }
    return nullptr;
}

QString AccountManager::currentUsername() const
{
    auto *a = qobject_cast<Account*>(currentAccount());
    return a ? a->username() : QString();
}

QObject* AccountManager::accountById(const QString &id) const
{
    for (auto *a : m_accounts) {
        if (a->id() == id) return a;
    }
    return nullptr;
}

Account* AccountManager::findById(const QString &id)
{
    for (auto *a : m_accounts) {
        if (a->id() == id) return a;
    }
    return nullptr;
}

QString AccountManager::mintColor() const
{
    static const QStringList palette = {
        "#0a84ff", "#bf5af2", "#ff375f", "#ff9f0a",
        "#32d74b", "#5e5ce6", "#64d2ff", "#ffd60a"
    };
    return palette.at(QRandomGenerator::global()->bounded(palette.size()));
}

QString AccountManager::addOffline(const QString &username)
{
    if (username.trimmed().isEmpty()) {
        emit error(QStringLiteral("Username cannot be empty"));
        return {};
    }
    auto *a = new Account(this);
    a->setId(QUuid::createUuid().toString(QUuid::WithoutBraces));
    a->setUsername(username.trimmed());
    a->setUuid(QUuid::createUuid().toString(QUuid::WithoutBraces));
    a->setType(Offline);
    a->addedAt = QDateTime::currentDateTime();
    a->setAvatarColor(mintColor());
    a->setActive(m_accounts.isEmpty());
    m_accounts.append(a);
    if (a->active()) m_activeId = a->id();
    persist();
    rebuildQmlCache();
    emit notify(QStringLiteral("Offline account \"%1\" added").arg(a->username()));
    return a->id();
}

void AccountManager::addMicrosoft(const QString &username,
                                   const QString &uuid,
                                   const QString &accessToken)
{
    if (username.isEmpty() || uuid.isEmpty()) {
        emit error(QStringLiteral("Microsoft 账户信息不完整"));
        return;
    }
    // 去重：已存在同 uuid 则更新
    QString uuidNoDash = uuid; uuidNoDash.remove('-');
    for (auto *a : m_accounts) {
        QString aUuid = a->uuid(); aUuid.remove('-');
        if (aUuid == uuidNoDash) {
            a->setUsername(username);
            a->setAccessToken(accessToken);
            a->tokenExpiresAt = QDateTime::currentDateTime().addSecs(86400);
            persist();
            rebuildQmlCache();
            emit notify(QStringLiteral("Microsoft 账户已更新：%1").arg(username));
            return;
        }
    }
    auto *a = new Account(this);
    a->setId(QUuid::createUuid().toString(QUuid::WithoutBraces));
    a->setUsername(username);
    a->setUuid(uuid);
    a->setAccessToken(accessToken);
    a->setType(Microsoft);
    a->tokenExpiresAt = QDateTime::currentDateTime().addSecs(86400);
    a->addedAt = QDateTime::currentDateTime();
    a->setAvatarColor(mintColor());
    a->setActive(true);
    m_accounts.append(a);
    m_activeId = a->id();
    persist();
    rebuildQmlCache();
    emit notify(QStringLiteral("Microsoft 正版账户已添加：%1").arg(username));
}

void AccountManager::addThirdParty(const QString &server,
                                   const QString &username,
                                   const QString &uuid,
                                   const QString &accessToken)
{
    if (server.isEmpty() || username.isEmpty()) {
        emit error(QStringLiteral("Server and username are required"));
        return;
    }
    auto *a = new Account(this);
    a->setId(QUuid::createUuid().toString(QUuid::WithoutBraces));
    a->setUsername(username);
    a->setUuid(uuid);
    a->setAccessToken(accessToken);
    a->setType(ThirdParty);
    a->tokenExpiresAt = QDateTime::currentDateTime().addSecs(86400);
    a->addedAt = QDateTime::currentDateTime();
    a->setAvatarColor(mintColor());
    a->setActive(true);
    m_accounts.append(a);
    m_activeId = a->id();
    persist();
    rebuildQmlCache();
    emit notify(QStringLiteral("第三方账户已添加：%1@%2").arg(username, server));
}

void AccountManager::remove(const QString &id)
{
    for (int i = 0; i < m_accounts.size(); ++i) {
        if (m_accounts[i]->id() == id) {
            m_accounts[i]->deleteLater();
            m_accounts.removeAt(i);
            if (m_activeId == id) {
                m_activeId = m_accounts.isEmpty() ? QString()
                                                  : m_accounts.first()->id();
            }
            break;
        }
    }
    persist();
    rebuildQmlCache();
}

void AccountManager::setActive(const QString &id)
{
    m_activeId = id;
    for (auto *a : m_accounts) a->setActive(a->id() == id);
    persist();
    rebuildQmlCache();
    emit currentAccountChanged();
}

void AccountManager::persist()
{
    const QString path = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)
                        + "/accounts.json";
    QDir().mkpath(QFileInfo(path).absolutePath());
    QJsonArray arr;
    for (const Account *a : m_accounts) {
        QJsonObject o;
        o["id"] = a->id();
        o["username"] = a->username();
        o["uuid"] = a->uuid();
        o["type"] = accountTypeToString(a->type());
        o["color"] = a->avatarColor();
        o["addedAt"] = a->addedAt.toString(Qt::ISODate);
        if (!a->accessToken().isEmpty())
            o["accessToken"] = a->accessToken();
        if (a->tokenExpiresAt.isValid())
            o["tokenExpiresAt"] = a->tokenExpiresAt.toString(Qt::ISODate);
        arr.append(o);
    }
    QJsonObject root;
    root["accounts"] = arr;
    root["active"] = m_activeId;
    QFile f(path);
    if (f.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        f.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
        f.close();
    }
}

void AccountManager::load()
{
    const QString path = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)
                        + "/accounts.json";
    QFile f(path);
    if (!f.exists() || !f.open(QIODevice::ReadOnly)) return;
    const QByteArray data = f.readAll();
    f.close();
    const QJsonDocument doc = QJsonDocument::fromJson(data);
    if (!doc.isObject()) return;
    const QJsonObject root = doc.object();
    m_activeId = root.value("active").toString();
    for (const auto &v : root.value("accounts").toArray()) {
        const QJsonObject o = v.toObject();
        auto *a = new Account(this);
        a->setId(o.value("id").toString());
        a->setUsername(o.value("username").toString());
        a->setUuid(o.value("uuid").toString());
        a->setAccessToken(o.value("accessToken").toString());
        a->setType(accountTypeFromString(o.value("type").toString()));
        a->setAvatarColor(o.value("color").toString("#0a84ff"));
        a->addedAt = QDateTime::fromString(o.value("addedAt").toString(), Qt::ISODate);
        a->tokenExpiresAt = QDateTime::fromString(o.value("tokenExpiresAt").toString(), Qt::ISODate);
        a->setActive(a->id() == m_activeId);
        if (!a->id().isEmpty()) m_accounts.append(a);
    }
}

void AccountManager::rebuildQmlCache()
{
    m_qmlAccounts.clear();
    for (auto *a : m_accounts) m_qmlAccounts.append(a);
    emit accountsChanged();
    emit currentAccountChanged();
}

#pragma once

#include <QObject>
#include <QString>
#include <QDateTime>
#include <QList>
#include <QJsonObject>

class Account : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString id READ id CONSTANT)
    Q_PROPERTY(QString username READ username NOTIFY changed)
    Q_PROPERTY(QString uuid READ uuid CONSTANT)
    Q_PROPERTY(QString accessToken READ accessToken CONSTANT)
    Q_PROPERTY(int type READ type NOTIFY changed)
    Q_PROPERTY(QString avatarColor READ avatarColor NOTIFY changed)
    Q_PROPERTY(bool active READ active NOTIFY changed)

public:
    explicit Account(QObject *parent = nullptr) : QObject(parent) {}
    QString id() const { return m_id; }
    QString username() const { return m_username; }
    QString uuid() const { return m_uuid; }
    QString accessToken() const { return m_accessToken; }
    int type() const { return m_type; }
    QString avatarColor() const { return m_avatarColor; }
    bool active() const { return m_active; }

    void setId(const QString &v)           { m_id = v; }
    void setUsername(const QString &v)     { m_username = v; emit changed(); }
    void setUuid(const QString &v)         { m_uuid = v; }
    void setAccessToken(const QString &v)  { m_accessToken = v; }
    void setType(int v)                    { m_type = v; emit changed(); }
    void setAvatarColor(const QString &v)  { m_avatarColor = v; emit changed(); }
    void setActive(bool v)                 { m_active = v; emit changed(); }

    QDateTime addedAt;
    QDateTime tokenExpiresAt;

signals:
    void changed();

private:
    QString m_id;
    QString m_username;
    QString m_uuid;
    QString m_accessToken;
    int     m_type = 0;
    QString m_avatarColor = "#0a84ff";
    bool    m_active = false;
};

class AccountManager : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QList<QObject*> accounts READ accountsAsObjects NOTIFY accountsChanged)
    Q_PROPERTY(QObject* currentAccount READ currentAccount NOTIFY currentAccountChanged)
    Q_PROPERTY(QString currentUsername READ currentUsername NOTIFY currentAccountChanged)

public:
    enum Type { Offline, Mojang, Microsoft, ThirdParty };
    Q_ENUM(Type)

    explicit AccountManager(QObject *parent = nullptr);

    QList<QObject*> accountsAsObjects() const { return m_qmlAccounts; }
    QObject* currentAccount() const;
    QString  currentUsername() const;
    Q_INVOKABLE QObject* accountById(const QString &id) const;

    Q_INVOKABLE QString addOffline(const QString &username);
    Q_INVOKABLE void    addMicrosoft(const QString &username,
                                      const QString &uuid,
                                      const QString &accessToken);
    Q_INVOKABLE void    addThirdParty(const QString &server,
                                      const QString &username,
                                      const QString &uuid,
                                      const QString &accessToken);
    Q_INVOKABLE void    remove(const QString &id);
    Q_INVOKABLE void    setActive(const QString &id);

    Q_INVOKABLE void    persist();
    Q_INVOKABLE void    load();

signals:
    void accountsChanged();
    void currentAccountChanged();
    void error(const QString &message);
    void notify(const QString &message);

private:
    QString mintColor() const;
    void rebuildQmlCache();
    Account* findById(const QString &id);

    QList<Account*> m_accounts;        // owned
    QList<QObject*> m_qmlAccounts;
    QString m_activeId;
};

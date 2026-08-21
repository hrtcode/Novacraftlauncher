#pragma once

#include <QObject>
#include <QList>
#include <QDateTime>

class ServerItem : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString name READ name NOTIFY changed)
    Q_PROPERTY(QString address READ address NOTIFY changed)
    Q_PROPERTY(int port READ port NOTIFY changed)
    Q_PROPERTY(QString status READ status NOTIFY changed)
    Q_PROPERTY(int players READ players NOTIFY changed)
    Q_PROPERTY(double latencyMs READ latencyMs NOTIFY changed)
public:
    explicit ServerItem(QObject *parent = nullptr) : QObject(parent) {}
    QString name() const { return m_name; }
    QString address() const { return m_address; }
    int port() const { return m_port; }
    QString status() const { return m_status; }
    int players() const { return m_players; }
    double latencyMs() const { return m_lat; }
    void setName(const QString &v)        { m_name = v; emit changed(); }
    void setAddress(const QString &v)     { m_address = v; emit changed(); }
    void setPort(int v)                   { m_port = v; emit changed(); }
    void setStatus(const QString &v)      { m_status = v; emit changed(); }
    void setPlayers(int v)                { m_players = v; emit changed(); }
    void setLatencyMs(double v)           { m_lat = v; emit changed(); }
signals:
    void changed();
private:
    QString m_name, m_address, m_status;
    int m_port = 25565, m_players = 0;
    double m_lat = 0;
};

class ServerManager : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QList<QObject*> servers READ serversAsObjects NOTIFY serversChanged)
public:
    explicit ServerManager(QObject *parent = nullptr);
    QList<QObject*> serversAsObjects() const { return m_qml; }
    Q_INVOKABLE void refresh();
    Q_INVOKABLE void addServer(const QString &name, const QString &addr, int port);
    Q_INVOKABLE void removeServer(const QString &addr, int port);
    Q_INVOKABLE void checkServer(const QString &addr, int port);
signals:
    void serversChanged();
    void notify(const QString &m);
private:
    QList<ServerItem*> m_items;
    QList<QObject*> m_qml;
    void seedDemo();
};

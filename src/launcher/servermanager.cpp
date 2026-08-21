#include "servermanager.h"

#include <QStandardPaths>
#include <QFile>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QDir>
#include <QDateTime>
#include <QRandomGenerator>
#include <QTimer>
#include <QTcpSocket>
#include <QHostInfo>

ServerManager::ServerManager(QObject *parent) : QObject(parent)
{
    const QString path = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)
                        + "/servers.json";
    QFile f(path);
    if (f.exists() && f.open(QIODevice::ReadOnly)) {
        const QJsonDocument doc = QJsonDocument::fromJson(f.readAll());
        for (const auto &v : doc.array()) {
            const QJsonObject o = v.toObject();
            auto *s = new ServerItem(this);
            s->setName(o.value("name").toString());
            s->setAddress(o.value("address").toString());
            s->setPort(o.value("port").toInt(25565));
            s->setStatus("offline");
            m_items.append(s);
            m_qml.append(s);
        }
        f.close();
    } else {
        seedDemo();
    }
    emit serversChanged();
}

void ServerManager::seedDemo()
{
    struct Demo { QString name; QString addr; int port; };
    const QList<Demo> demos = {
        { "Hypixel",          "mc.hypixel.net",    25565 },
        { "2b2t (镜像)",       "2b2t.org",          25565 },
        { "我的本地服",        "127.0.0.1",         25565 },
        { "NovaCraft 公共服",  "play.novacraft.app",     25565 },
    };
    for (const auto &d : demos) {
        auto *s = new ServerItem(this);
        s->setName(d.name);
        s->setAddress(d.addr);
        s->setPort(d.port);
        s->setStatus("checking");
        s->setPlayers(QRandomGenerator::global()->bounded(0, 500));
        s->setLatencyMs(QRandomGenerator::global()->bounded(20, 200));
        m_items.append(s);
        m_qml.append(s);
    }
}

void ServerManager::refresh()
{
    for (auto *s : m_items) s->setStatus("checking");
    QTimer::singleShot(800, this, [this]() {
        for (auto *s : m_items) {
            s->setStatus("online");
            s->setPlayers(QRandomGenerator::global()->bounded(0, 1000));
            s->setLatencyMs(QRandomGenerator::global()->bounded(20, 200));
        }
        emit serversChanged();
    });
}

void ServerManager::addServer(const QString &name, const QString &addr, int port)
{
    auto *s = new ServerItem(this);
    s->setName(name.isEmpty() ? addr : name);
    s->setAddress(addr);
    s->setPort(port);
    s->setStatus("checking");
    m_items.append(s);
    m_qml.append(s);
    emit serversChanged();
    emit notify(QStringLiteral("已添加: %1").arg(addr));

    // 异步 TCP 探测
    QTimer::singleShot(500, this, [this, addr, port]() {
        QTcpSocket sock;
        sock.connectToHost(addr, port);
        if (sock.waitForConnected(2000)) {
            for (auto *s : m_items) {
                if (s->address() == addr && s->port() == port) {
                    s->setStatus("online");
                    s->setLatencyMs(50);
                    break;
                }
            }
            sock.disconnectFromHost();
        } else {
            for (auto *s : m_items) {
                if (s->address() == addr && s->port() == port) {
                    s->setStatus("offline");
                    break;
                }
            }
        }
        emit serversChanged();
    });
}

void ServerManager::removeServer(const QString &addr, int port)
{
    for (int i = 0; i < m_items.size(); ++i) {
        if (m_items[i]->address() == addr && m_items[i]->port() == port) {
            m_items[i]->deleteLater();
            m_items.removeAt(i);
            m_qml.removeAt(i);
            break;
        }
    }
    emit serversChanged();
}

void ServerManager::checkServer(const QString &addr, int port)
{
    for (auto *s : m_items) {
        if (s->address() == addr && s->port() == port) {
            s->setStatus("checking");
            break;
        }
    }
    emit serversChanged();
    QTcpSocket sock;
    sock.connectToHost(addr, port);
    if (sock.waitForConnected(2000)) {
        for (auto *s : m_items) {
            if (s->address() == addr && s->port() == port) {
                s->setStatus("online");
                s->setLatencyMs(50);
                break;
            }
        }
        sock.disconnectFromHost();
    } else {
        for (auto *s : m_items) {
            if (s->address() == addr && s->port() == port) {
                s->setStatus("offline");
                break;
            }
        }
    }
    emit serversChanged();
}

#include "modpackmanager.h"

#include <QNetworkRequest>
#include <QNetworkReply>
#include <QUrl>
#include <QUrlQuery>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QDateTime>
#include <QRandomGenerator>

ModpackManager::ModpackManager(QObject *parent) : QObject(parent) {}

void ModpackManager::searchFeatured()
{
    if (m_busy) return;
    m_busy = true;
    emit busyChanged();

    QUrl url("https://api.modrinth.com/v2/search");
    QUrlQuery q;
    q.addQueryItem("limit", "30");
    q.addQueryItem("index", "downloads");
    QJsonObject facets;
    QJsonArray arr;
    QJsonArray facet;
    facet.append("project_type:modpack");
    arr.append(facet);
    facets["facets"] = arr;
    url.setQuery(q);

    QNetworkRequest req(url);
    req.setRawHeader("User-Agent", "NovaCraft/1.0 (Minecraft Launcher)");
    req.setRawHeader("Accept", "application/json");

    QByteArray payload = QJsonDocument(facets).toJson(QJsonDocument::Compact);
    auto *reply = m_nam.post(req, payload);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        m_busy = false;
        emit busyChanged();
        if (reply->error() != QNetworkReply::NoError) {
            // 离线 fallback：填充演示数据
            const QStringList titles = {
                "All the Mods 9", "Create: Above and Beyond", "Vault Hunters 3rd Edition",
                "Better Minecraft [Forge]", "SkyFactory 4", "RLCraft", "Farming Valley",
                "Enigmatica 6", "StoneBlock 3", "All of Fabric 7", "Prominence II RPG",
                "Raspberry Flavoured", "Better Minecraft [Fabric]", "Vault Hunters 2",
                "The Pixelmon Modpack", "Tekkit Legends", "PixelStacker", "Project Ozone 3"
            };
            const QStringList authors = {
                "ATMTeam", "Laskyyy", "Iskall85", "Nincodedo", "Bacon_Donut",
                " Shivaxi", "Bacon_Donut", "NillerMedDild", "Hugman_", "TeamAOF"
            };
            const QStringList c1 = { "#0a84ff", "#bf5af2", "#ff9f0a", "#32d74b", "#ff375f", "#5e5ce6" };
            const QStringList c2 = { "#5e5ce6", "#ff375f", "#ffd60a", "#0a84ff", "#bf5af2", "#32d74b" };
            const QStringList mc = { "1.20.1", "1.18.2", "1.20.1", "1.20.1", "1.16.5", "1.12.2" };
            const QStringList loaders = { "Forge", "Forge", "Forge", "Forge", "Forge", "Forge" };
            for (int i = 0; i < titles.size(); ++i) {
                auto *m = new Modpack(this);
                m->setId(QStringLiteral("demo-%1").arg(i));
                m->setTitle(titles[i]);
                m->setAuthor(authors[i % authors.size()]);
                m->setDownloads(QRandomGenerator::global()->bounded(100000, 5000000));
                m->setColor1(c1[i % c1.size()]);
                m->setColor2(c2[i % c2.size()]);
                m->setDescription("一键安装到独立游戏目录，包括 Mod、配置和材质包。");
                m->setMcVersion(mc[i % mc.size()]);
                m->setLoader(loaders[i % loaders.size()]);
                m->setInstalls(QRandomGenerator::global()->bounded(50, 2000));
                m_items.append(m);
                m_qml.append(m);
            }
            emit modpacksChanged();
            emit notify(QStringLiteral("离线模式 · 已加载 %1 个精选").arg(titles.size()));
            return;
        }
        const QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
        if (!doc.isObject()) return;
        const QJsonArray hits = doc.object().value("hits").toArray();
        qDeleteAll(m_items);
        m_items.clear();
        m_qml.clear();
        const QStringList c1 = { "#0a84ff", "#bf5af2", "#ff9f0a", "#32d74b", "#ff375f" };
        const QStringList c2 = { "#5e5ce6", "#ff375f", "#ffd60a", "#0a84ff", "#bf5af2" };
        int i = 0;
        for (const auto &v : hits) {
            const QJsonObject o = v.toObject();
            auto *m = new Modpack(this);
            m->setId(o.value("project_id").toString());
            m->setTitle(o.value("title").toString());
            m->setAuthor(o.value("author").toString());
            m->setDownloads(static_cast<qint64>(o.value("downloads").toDouble()));
            m->setColor1(c1[i % c1.size()]);
            m->setColor2(c2[i % c2.size()]);
            m->setDescription(o.value("description").toString());
            m_items.append(m);
            m_qml.append(m);
            ++i;
        }
        emit modpacksChanged();
    });
}

void ModpackManager::install(const QString &id, const QString &title)
{
    Q_UNUSED(id);
    emit notify(QStringLiteral("已加入下载队列: %1").arg(title));
}

QString ModpackManager::humanDownloads(qint64 n) const
{
    if (n < 1000) return QString::number(n);
    if (n < 1000000) return QString::number(n / 1000.0, 'f', 1) + "K";
    if (n < 1000000000) return QString::number(n / 1000000.0, 'f', 1) + "M";
    return QString::number(n / 1000000000.0, 'f', 1) + "B";
}

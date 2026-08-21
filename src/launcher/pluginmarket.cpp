#include "pluginmarket.h"
#include "servercontroller.h"

#include <QNetworkRequest>
#include <QNetworkReply>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QUrl>
#include <QUrlQuery>
#include <QDebug>

PluginMarket::PluginMarket(QObject *parent) : QObject(parent) {}

void PluginMarket::setBusy(bool b)
{
    if (m_busy == b) return;
    m_busy = b;
    emit busyChanged();
}

void PluginMarket::search(const QString &query)
{
    setBusy(true);
    m_results.clear();
    emit resultsChanged();

    QUrl url("https://api.modrinth.com/v2/search");
    QUrlQuery q;
    q.addQueryItem("limit", "40");
    if (!query.isEmpty()) q.addQueryItem("query", query);
    QStringList facets;
    facets << QStringLiteral("[\"project_type:mod\"]");
    if (!m_version.isEmpty()) facets << QStringLiteral("[\"versions:%1\"]").arg(m_version);
    if (!m_loader.isEmpty())   facets << QStringLiteral("[\"categories:%1\"]").arg(m_loader);
    q.addQueryItem("facets", "[" + facets.join(",") + "]");
    q.addQueryItem("index", "downloads");
    url.setQuery(q);

    QNetworkRequest req{url};
    req.setRawHeader("User-Agent", "NovaCraft/1.0");
    req.setTransferTimeout(8000);

    auto *reply = m_nam.get(req);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        setBusy(false);
        if (reply->error() != QNetworkReply::NoError) {
            emit error(QStringLiteral("插件市场搜索失败: %1").arg(reply->errorString()));
            return;
        }
        const QJsonObject root = QJsonDocument::fromJson(reply->readAll()).object();
        const QJsonArray hits = root.value(QStringLiteral("hits")).toArray();
        QVariantList out;
        for (const auto &h : hits) {
            const QJsonObject o = h.toObject();
            QVariantMap m;
            m["id"]          = o.value("project_id").toString();
            m["slug"]        = o.value("slug").toString();
            m["title"]       = o.value("title").toString();
            m["description"] = o.value("description").toString();
            m["iconUrl"]     = o.value("icon_url").toString();
            m["downloads"]   = o.value("downloads").toVariant().toLongLong();
            m["author"]      = o.value("author").toString();
            out.append(m);
        }
        m_results = out;
        emit resultsChanged();
    });
}

void PluginMarket::install(const QString &slug, const QString &title, const QString &instanceId)
{
    if (!m_server) { emit error("插件市场未初始化"); return; }
    setBusy(true);
    const QString ver = m_version;
    QUrl url(QStringLiteral("https://api.modrinth.com/v2/project/%1/version").arg(slug));
    QUrlQuery q;
    if (!ver.isEmpty()) q.addQueryItem("game_versions", "[\"" + ver + "\"]");
    url.setQuery(q);

    QNetworkRequest req{url};
    req.setRawHeader("User-Agent", "NovaCraft/1.0");
    req.setTransferTimeout(8000);

    auto *reply = m_nam.get(req);
    connect(reply, &QNetworkReply::finished, this, [this, reply, slug, title, instanceId]() {
        reply->deleteLater();
        setBusy(false);
        if (reply->error() != QNetworkReply::NoError) {
            emit error(QStringLiteral("获取插件版本失败: %1").arg(reply->errorString()));
            return;
        }
        const QJsonArray vers = QJsonDocument::fromJson(reply->readAll()).array();
        if (vers.isEmpty()) {
            emit error(QStringLiteral("插件「%1」没有匹配版本 %2").arg(title, m_version));
            return;
        }
        const QJsonObject v = vers.first().toObject();
        const QJsonArray files = v.value(QStringLiteral("files")).toArray();
        QString url;
        for (const auto &f : files) {
            const QJsonObject fo = f.toObject();
            if (fo.value(QStringLiteral("primary")).toBool(false)) {
                url = fo.value(QStringLiteral("url")).toString();
                break;
            }
        }
        if (url.isEmpty() && !files.isEmpty())
            url = files.first().toObject().value(QStringLiteral("url")).toString();
        if (url.isEmpty()) {
            emit error(QStringLiteral("插件「%1」找不到下载文件").arg(title));
            return;
        }
        m_server->installPlugin(instanceId, title, url);
    });
}

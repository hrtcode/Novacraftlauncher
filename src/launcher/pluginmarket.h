#pragma once

#include <QObject>
#include <QNetworkAccessManager>
#include <QVariantList>

class ServerController;

// 服务端插件市场：基于 Modrinth，按游戏版本 + loader（paper/purpur/fabric）过滤
class PluginMarket : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool         busy    READ busy    NOTIFY busyChanged)
    Q_PROPERTY(QVariantList results READ results NOTIFY resultsChanged)
    Q_PROPERTY(QString      version READ version WRITE setVersion NOTIFY versionChanged)
    Q_PROPERTY(QString      loader  READ loader  WRITE setLoader  NOTIFY loaderChanged)

public:
    explicit PluginMarket(QObject *parent = nullptr);

    bool         busy()    const { return m_busy; }
    QVariantList results() const { return m_results; }
    QString      version() const { return m_version; }
    QString      loader()  const { return m_loader; }

    void setVersion(const QString &v) { if (m_version != v) { m_version = v; emit versionChanged(); } }
    void setLoader(const QString &v)  { if (m_loader != v)  { m_loader  = v; emit loaderChanged(); } }
    void setServerController(ServerController *s) { m_server = s; }

    Q_INVOKABLE void search(const QString &query = QString());
    Q_INVOKABLE void install(const QString &slug,
                             const QString &title,
                             const QString &instanceId);

signals:
    void busyChanged();
    void resultsChanged();
    void versionChanged();
    void loaderChanged();
    void error(const QString &msg);
    void notify(const QString &msg);

private:
    void setBusy(bool b);

    QNetworkAccessManager m_nam;
    ServerController *m_server = nullptr;
    bool m_busy = false;
    QVariantList m_results;
    QString m_version;
    QString m_loader;
};

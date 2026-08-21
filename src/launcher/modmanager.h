#pragma once

#include <QObject>
#include <QString>
#include <QStringList>
#include <QList>
#include <QHash>
#include <QJsonObject>
#include <QNetworkAccessManager>

class ModProject : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString id READ getId CONSTANT)
    Q_PROPERTY(QString slug READ getSlug CONSTANT)
    Q_PROPERTY(QString title READ getTitle CONSTANT)
    Q_PROPERTY(QString description READ getDescription CONSTANT)
    Q_PROPERTY(QString iconUrl READ getIconUrl CONSTANT)
    Q_PROPERTY(QString author READ getAuthor CONSTANT)
    Q_PROPERTY(int downloads READ getDownloads CONSTANT)
    Q_PROPERTY(QStringList gameVersions READ getGameVersions CONSTANT)
    Q_PROPERTY(QStringList loaders READ getLoaders CONSTANT)
public:
    explicit ModProject(QObject *parent = nullptr) : QObject(parent) {}
    QString m_id, m_slug, m_title, m_description, m_iconUrl, m_author;
    QStringList m_gameVersions, m_loaders;
    int m_downloads = 0;
    QString getId() const { return m_id; }
    QString getSlug() const { return m_slug; }
    QString getTitle() const { return m_title; }
    QString getDescription() const { return m_description; }
    QString getIconUrl() const { return m_iconUrl; }
    QString getAuthor() const { return m_author; }
    int getDownloads() const { return m_downloads; }
    QStringList getGameVersions() const { return m_gameVersions; }
    QStringList getLoaders() const { return m_loaders; }
};

// 真实 Modrinth 集成
class ModManager : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QList<QObject*> mods READ modsAsObjects NOTIFY modsChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)

public:
    explicit ModManager(QObject *parent = nullptr);
    QList<QObject*> modsAsObjects() const { return m_qml; }
    bool busy() const { return m_busy; }

    Q_INVOKABLE void search(const QString &query,
                            const QString &gameVersion = QString(),
                            const QString &loader = QString());
    Q_INVOKABLE void loadFeatured();
    Q_INVOKABLE void resolveDownloadUrl(const QString &projectId,
                                         const QString &gameVersion,
                                         const QString &loader = "fabric");
    Q_INVOKABLE void installMod(const QString &projectId, const QString &gameVersion,
                                 const QString &loader, const QString &instancePath);
    Q_INVOKABLE QString lastResolvedUrl() const { return m_lastUrl; }
    Q_INVOKABLE QString lastResolvedFileName() const { return m_lastFileName; }
    Q_INVOKABLE QString humanDownloads(qint64 n) const;
    // 给 QML 用来切到当前版本搜：返回当前 default (空) + 备用 (1.21.11 → 1.21)
    Q_INVOKABLE QString lastQuery() const { return m_lastQuery; }
    Q_INVOKABLE QString lastGameVersion() const { return m_lastGameVersion; }

signals:
    void modsChanged();
    void busyChanged();
    void notify(const QString &m);
    void error(const QString &m);
    void downloadUrlReady(const QString &projectId, const QString &url, const QString &fileName);
    void modInstalled(const QString &filePath);

private:
    QNetworkAccessManager m_nam;
    QList<ModProject*> m_items;
    QList<QObject*> m_qml;
    bool m_busy = false;
    QString m_lastUrl;
    QString m_lastFileName;
    QString m_lastQuery;
    QString m_lastGameVersion;
    // 缓存：5 个最近 query 结果（避免重复请求）
    struct CachedResult {
        QString key;
        QList<ModProject*> items;
        QList<QObject*> qml;
    };
    QList<CachedResult> m_cache;
    static constexpr int kCacheSize = 5;
    QString cacheKey(const QString &q, const QString &gv, const QString &loader) const;

    void parseSearch(const QJsonDocument &doc, const QString &q, const QString &gv, const QString &loader);
    void onDownloadUrlResolved(const QString &projectId, const QString &url, const QString &fileName);
};

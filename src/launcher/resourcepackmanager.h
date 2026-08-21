#pragma once

#include <QObject>
#include <QList>
#include <QNetworkAccessManager>

class ResourceItem : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString id READ id CONSTANT)
    Q_PROPERTY(QString title READ title CONSTANT)
    Q_PROPERTY(QString description READ description CONSTANT)
    Q_PROPERTY(QString author READ author CONSTANT)
    Q_PROPERTY(QString thumbnailUrl READ thumbnailUrl CONSTANT)
    Q_PROPERTY(qint64 downloads READ downloads CONSTANT)
public:
    explicit ResourceItem(QObject *parent = nullptr) : QObject(parent) {}
    QString id() const { return m_id; }
    QString title() const { return m_title; }
    QString description() const { return m_desc; }
    QString author() const { return m_author; }
    QString thumbnailUrl() const { return m_thumb; }
    qint64 downloads() const { return m_dl; }
    void setId(const QString &v)            { m_id = v; }
    void setTitle(const QString &v)         { m_title = v; }
    void setDescription(const QString &v)   { m_desc = v; }
    void setAuthor(const QString &v)        { m_author = v; }
    void setThumbnailUrl(const QString &v)  { m_thumb = v; }
    void setDownloads(qint64 v)             { m_dl = v; }
private:
    QString m_id, m_title, m_desc, m_author, m_thumb;
    qint64 m_dl = 0;
};

class ResourcePackManager : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QList<QObject*> resourcePacks READ resourcePacksAsObjects NOTIFY resourcePacksChanged)
    Q_PROPERTY(QList<QObject*> shaders READ shadersAsObjects NOTIFY shadersChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
public:
    explicit ResourcePackManager(QObject *parent = nullptr);

    QList<QObject*> resourcePacksAsObjects() const { return m_qmlRP; }
    QList<QObject*> shadersAsObjects() const { return m_qmlSh; }
    bool busy() const { return m_busy; }

    Q_INVOKABLE void search(const QString &versionId);
    Q_INVOKABLE void searchShaders(const QString &versionId);
    Q_INVOKABLE void install(const QString &id, const QString &version);
    Q_INVOKABLE void installShader(const QString &id, const QString &version);
    Q_INVOKABLE QString humanDownloads(qint64 n) const;

signals:
    void resourcePacksChanged();
    void shadersChanged();
    void busyChanged();
    void notify(const QString &m);
    void error(const QString &m);
private:
    void runSearch(const QString &projectType, bool isShader);
    QList<ResourceItem*> m_rp, m_sh;
    QList<QObject*> m_qmlRP, m_qmlSh;
    bool m_busy = false;
    QNetworkAccessManager m_nam;
};

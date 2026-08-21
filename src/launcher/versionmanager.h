#pragma once

#include <QObject>
#include <QString>
#include <QList>
#include <QDateTime>

class Version : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString id READ id CONSTANT)
    Q_PROPERTY(QString type READ type CONSTANT)
    Q_PROPERTY(QString minecraftVersion READ minecraftVersion CONSTANT)
    Q_PROPERTY(bool installed READ installed CONSTANT)
    Q_PROPERTY(qint64 sizeBytes READ sizeBytes CONSTANT)
    Q_PROPERTY(QString icon READ icon CONSTANT)
    Q_PROPERTY(QDateTime releasedAt READ releasedAt CONSTANT)

public:
    explicit Version(QObject *parent = nullptr) : QObject(parent) {}
    QString id() const { return m_id; }
    QString type() const { return m_type; }
    QString minecraftVersion() const { return m_mcVersion; }
    bool installed() const { return m_installed; }
    qint64 sizeBytes() const { return m_size; }
    QString icon() const { return m_icon; }
    QDateTime releasedAt() const { return m_releasedAt; }

    void setId(const QString &v)         { m_id = v; }
    void setType(const QString &v)       { m_type = v; }
    void setMinecraftVersion(const QString &v) { m_mcVersion = v; }
    void setInstalled(bool v)            { m_installed = v; }
    void setSizeBytes(qint64 v)          { m_size = v; }
    void setIcon(const QString &v)       { m_icon = v; }
    void setReleasedAt(const QDateTime &v){ m_releasedAt = v; }

signals:
    void changed();

private:
    QString m_id, m_type, m_mcVersion, m_icon;
    bool m_installed = false;
    qint64 m_size = 0;
    QDateTime m_releasedAt;
};

class MojangApi;
class VersionManager : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QList<QObject*> installed READ installedAsObjects NOTIFY installedChanged)
    Q_PROPERTY(QList<QObject*> available READ availableAsObjects NOTIFY availableChanged)
    Q_PROPERTY(QString currentVersionId READ currentVersionId WRITE setCurrentVersionId NOTIFY currentVersionIdChanged)

public:
    explicit VersionManager(QObject *parent = nullptr);

    QList<QObject*> installedAsObjects() const { return m_qmlInstalled; }
    QList<QObject*> availableAsObjects() const { return m_qmlAvailable; }
    QString currentVersionId() const { return m_currentId; }
    void setCurrentVersionId(const QString &id);

    // 注入 MojangApi（让 installVersion 能真去联网）
    void setMojangApi(MojangApi *api);

    Q_INVOKABLE void refreshAvailable();
    Q_INVOKABLE void installVersion(const QString &id);
    Q_INVOKABLE QString installedDir() const;
    // 接收 LauncherManager 扫描到的本地 .minecraft 版本，合并进 installed
    Q_INVOKABLE void addLocalMinecraftVersions(const QStringList &ids);

signals:
    void installedChanged();
    void availableChanged();
    void currentVersionIdChanged();
    void notify(const QString &message);

private slots:
    void onVersionJsonReady(const QString &versionId);

private:
    void seedInstalled();
    void seedAvailable();
    void rebuildCaches();

    MojangApi *m_mojangApi = nullptr;
    QString m_pendingInstallId;

    QList<Version*> m_installed;
    QList<Version*> m_available;
    QList<QObject*> m_qmlInstalled;
    QList<QObject*> m_qmlAvailable;
    QString m_currentId;
};

#pragma once

#include <QObject>
#include <QString>
#include <QStringList>
#include <QDateTime>
#include <QList>
#include <QJsonObject>
#include <QNetworkAccessManager>

// Mojang 官方 API 客户端
//   https://launchermeta.mojang.com/mc/game/version_manifest.json
//   https://launcher.mojang.com/v1/objects/{hash}/{path}
//   https://resources.download.minecraft.net/{first2}/{hash}
class MojangVersionSummary : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString id READ id CONSTANT)
    Q_PROPERTY(QString type READ type CONSTANT)
    Q_PROPERTY(QString url READ url CONSTANT)
    Q_PROPERTY(QDateTime releaseTime READ releaseTime CONSTANT)
public:
    explicit MojangVersionSummary(QObject *parent = nullptr) : QObject(parent) {}
    QString id() const { return m_id; }
    QString type() const { return m_type; }
    QString url() const { return m_url; }
    QDateTime releaseTime() const { return m_releaseTime; }
    void setId(const QString &v)          { m_id = v; }
    void setType(const QString &v)        { m_type = v; }
    void setUrl(const QString &v)         { m_url = v; }
    void setReleaseTime(const QDateTime &v){ m_releaseTime = v; }
private:
    QString m_id, m_type, m_url;
    QDateTime m_releaseTime;
};

class MojangApi : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QList<QObject*> versions READ versionsAsObjects NOTIFY versionsChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)

public:
    explicit MojangApi(QObject *parent = nullptr);
    QList<QObject*> versionsAsObjects() const { return m_qml; }
    bool busy() const { return m_busy; }

    Q_INVOKABLE void refreshManifest();
    // 拉单个 version json，versionId 是 version_manifest 里某条目的 id
    Q_INVOKABLE void fetchVersionJson(const QString &versionId);
    // 解析 version json 后能用 m_currentVersion 拿到 raw json
    QJsonObject currentVersionJson() const { return m_currentVersionJson; }
    Q_INVOKABLE QString versionMainClass() const;
    Q_INVOKABLE QStringList versionLibraries() const;
    Q_INVOKABLE QStringList versionAssetIndexArgs() const;
    Q_INVOKABLE QString versionClientJarUrl() const;
    Q_INVOKABLE QString versionClientJarPath() const;
    Q_INVOKABLE QStringList versionJvmArgs() const;

signals:
    void versionsChanged();
    void busyChanged();
    void notify(const QString &m);
    void error(const QString &m);
    void versionJsonReady(const QString &versionId);

private:
    QList<MojangVersionSummary*> m_versions;
    QList<QObject*> m_qml;
    bool m_busy = false;
    QString m_currentId;
    QJsonObject m_currentVersionJson;
    QNetworkAccessManager m_nam;

    void parseManifest(const QJsonObject &root);
    void parseVersionJson(const QJsonObject &root);
};

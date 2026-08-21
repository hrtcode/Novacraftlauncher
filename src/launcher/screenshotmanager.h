#pragma once

#include <QObject>
#include <QList>
#include <QDateTime>

class ScreenshotItem : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString name READ name CONSTANT)
    Q_PROPERTY(QString path READ path CONSTANT)
    Q_PROPERTY(QDateTime takenAt READ takenAt CONSTANT)
    Q_PROPERTY(qint64 sizeBytes READ sizeBytes CONSTANT)
public:
    explicit ScreenshotItem(QObject *parent = nullptr) : QObject(parent) {}
    QString name() const { return m_name; }
    QString path() const { return m_path; }
    QDateTime takenAt() const { return m_takenAt; }
    qint64 sizeBytes() const { return m_size; }
    void setName(const QString &v)        { m_name = v; }
    void setPath(const QString &v)        { m_path = v; }
    void setTakenAt(const QDateTime &v)   { m_takenAt = v; }
    void setSizeBytes(qint64 v)           { m_size = v; }
private:
    QString m_name, m_path;
    QDateTime m_takenAt;
    qint64 m_size = 0;
};

class ScreenshotManager : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QList<QObject*> screenshots READ screenshotsAsObjects NOTIFY screenshotsChanged)
public:
    explicit ScreenshotManager(QObject *parent = nullptr);
    QList<QObject*> screenshotsAsObjects() const { return m_qml; }
    Q_INVOKABLE void refresh(const QString &versionId);
signals:
    void screenshotsChanged();
private:
    QList<ScreenshotItem*> m_items;
    QList<QObject*> m_qml;
    QString m_currentVersion;
};

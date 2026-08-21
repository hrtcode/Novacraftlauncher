#pragma once

#include <QObject>
#include <QList>
#include <QStringList>
#include <QDateTime>

class WorldItem : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString name READ name CONSTANT)
    Q_PROPERTY(QString lastPlayed READ lastPlayed CONSTANT)
    Q_PROPERTY(qint64  sizeBytes READ sizeBytes CONSTANT)
    Q_PROPERTY(QString color READ color CONSTANT)
    Q_PROPERTY(QString mode READ mode CONSTANT)
public:
    explicit WorldItem(QObject *parent = nullptr) : QObject(parent) {}
    QString name() const { return m_name; }
    QString lastPlayed() const { return m_last; }
    qint64  sizeBytes() const { return m_size; }
    QString color() const { return m_color; }
    QString mode() const { return m_mode; }
    void setName(const QString &v)        { m_name = v; }
    void setLastPlayed(const QString &v)  { m_last = v; }
    void setSizeBytes(qint64 v)           { m_size = v; }
    void setColor(const QString &v)       { m_color = v; }
    void setMode(const QString &v)        { m_mode = v; }
private:
    QString m_name, m_last, m_color, m_mode;
    qint64  m_size = 0;
};

class WorldManager : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QList<QObject*> worlds READ worldsAsObjects NOTIFY worldsChanged)
public:
    explicit WorldManager(QObject *parent = nullptr);
    QList<QObject*> worldsAsObjects() const { return m_qmlWorlds; }
    Q_INVOKABLE void refresh(const QString &versionId);
    Q_INVOKABLE void backup(const QString &name);
    Q_INVOKABLE void backupAll();
    Q_INVOKABLE void remove(const QString &name);
    Q_INVOKABLE QString openBackupDir() const;

signals:
    void worldsChanged();
    void notify(const QString &m);
    void error(const QString &m);
private:
    QList<WorldItem*> m_worlds;
    QList<QObject*>   m_qmlWorlds;
    QString m_currentVersion;
};

#pragma once

#include <QObject>
#include <QString>
#include <QStringList>
#include <QList>
#include <QDateTime>

class InstanceInfo : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString name READ name CONSTANT)
    Q_PROPERTY(QString path READ path CONSTANT)
    Q_PROPERTY(QString gameVersion READ gameVersion CONSTANT)
    Q_PROPERTY(QString loader READ loader CONSTANT)
    Q_PROPERTY(QDateTime created READ created CONSTANT)
public:
    explicit InstanceInfo(QObject *parent = nullptr) : QObject(parent) {}
    QString m_name, m_path, m_gameVersion, m_loader;
    QDateTime m_created;
    QString name() const { return m_name; }
    QString path() const { return m_path; }
    QString gameVersion() const { return m_gameVersion; }
    QString loader() const { return m_loader; }
    QDateTime created() const { return m_created; }
};

class InstanceManager : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QList<QObject*> instances READ instancesAsObjects NOTIFY instancesChanged)
    Q_PROPERTY(QString currentInstance READ currentInstance NOTIFY currentInstanceChanged)
    Q_PROPERTY(QStringList instanceDirs READ instanceDirs NOTIFY instanceDirsChanged)

public:
    explicit InstanceManager(QObject *parent = nullptr);

    QList<QObject*> instancesAsObjects() const { return m_qml; }
    QString currentInstance() const { return m_current; }
    QStringList instanceDirs() const { return m_dirs; }

    Q_INVOKABLE void refresh();
    Q_INVOKABLE bool createInstance(const QString &name, const QString &gameVersion, const QString &loader);
    Q_INVOKABLE bool deleteInstance(const QString &name);
    Q_INVOKABLE bool setCurrent(const QString &name);
    Q_INVOKABLE QString instancePath(const QString &name) const;
    Q_INVOKABLE QString instancesRoot() const;

signals:
    void instancesChanged();
    void currentInstanceChanged();
    void instanceDirsChanged();
    void notify(const QString &m);
    void error(const QString &m);

private:
    QList<InstanceInfo*> m_items;
    QList<QObject*> m_qml;
    QString m_current = "default";
    QStringList m_dirs;
    QString rootDir() const;
    void loadIndex();
    void saveIndex();
};

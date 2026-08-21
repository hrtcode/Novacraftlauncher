#pragma once

#include <QObject>
#include <QString>
#include <QStringList>

class JavaUtils : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QStringList found READ found NOTIFY foundChanged)
    Q_PROPERTY(QString current READ current WRITE setCurrent NOTIFY currentChanged)

public:
    explicit JavaUtils(QObject *parent = nullptr);
    QStringList found() const { return m_found; }
    QString current() const { return m_current; }
    void setCurrent(const QString &path);

    Q_INVOKABLE void scan();
    Q_INVOKABLE QString pickRecommended(const QString &mcVersion) const;
    Q_INVOKABLE QString defaultJavaPath() const;

signals:
    void foundChanged();
    void currentChanged();
    void notify(const QString &message);

private:
    QStringList m_found;
    QString     m_current;
};

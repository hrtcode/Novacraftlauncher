#pragma once

#include <QObject>
#include <QList>
#include <QNetworkAccessManager>

class Modpack : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString id READ id CONSTANT)
    Q_PROPERTY(QString title READ title CONSTANT)
    Q_PROPERTY(QString author READ author CONSTANT)
    Q_PROPERTY(qint64 downloads READ downloads CONSTANT)
    Q_PROPERTY(QString color1 READ color1 CONSTANT)
    Q_PROPERTY(QString color2 READ color2 CONSTANT)
    Q_PROPERTY(QString description READ description CONSTANT)
    Q_PROPERTY(QString mcVersion READ mcVersion CONSTANT)
    Q_PROPERTY(QString loader READ loader CONSTANT)
    Q_PROPERTY(int installs READ installs CONSTANT)
public:
    explicit Modpack(QObject *parent = nullptr) : QObject(parent) {}
    QString id() const { return m_id; }
    QString title() const { return m_title; }
    QString author() const { return m_author; }
    qint64  downloads() const { return m_dl; }
    QString color1() const { return m_c1; }
    QString color2() const { return m_c2; }
    QString description() const { return m_desc; }
    QString mcVersion() const { return m_mc; }
    QString loader() const { return m_loader; }
    int installs() const { return m_inst; }

    void setId(const QString &v)            { m_id = v; }
    void setTitle(const QString &v)         { m_title = v; }
    void setAuthor(const QString &v)        { m_author = v; }
    void setDownloads(qint64 v)             { m_dl = v; }
    void setColor1(const QString &v)        { m_c1 = v; }
    void setColor2(const QString &v)        { m_c2 = v; }
    void setDescription(const QString &v)   { m_desc = v; }
    void setMcVersion(const QString &v)     { m_mc = v; }
    void setLoader(const QString &v)        { m_loader = v; }
    void setInstalls(int v)                 { m_inst = v; }
private:
    QString m_id, m_title, m_author, m_c1, m_c2, m_desc, m_mc, m_loader;
    qint64 m_dl = 0;
    int m_inst = 0;
};

class ModpackManager : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QList<QObject*> modpacks READ modpacksAsObjects NOTIFY modpacksChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
public:
    explicit ModpackManager(QObject *parent = nullptr);
    QList<QObject*> modpacksAsObjects() const { return m_qml; }
    bool busy() const { return m_busy; }

    Q_INVOKABLE void searchFeatured();
    Q_INVOKABLE void install(const QString &id, const QString &title);
    Q_INVOKABLE QString humanDownloads(qint64 n) const;

signals:
    void modpacksChanged();
    void busyChanged();
    void notify(const QString &m);
private:
    QList<Modpack*> m_items;
    QList<QObject*> m_qml;
    bool m_busy = false;
    QNetworkAccessManager m_nam;
};

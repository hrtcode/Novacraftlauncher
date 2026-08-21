#pragma once

#include <QObject>
#include <QString>
#include <QStringList>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QFile>

// .mrpack 整合包安装器
//   .mrpack 本质是 zip，包含 modrinth.index.json + overrides/ + client/...
class ModpackInstaller : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QString statusMessage READ statusMessage NOTIFY statusMessageChanged)

public:
    explicit ModpackInstaller(QObject *parent = nullptr);
    ~ModpackInstaller() override;

    bool busy() const { return m_busy; }
    QString statusMessage() const { return m_status; }

    // 安装本地 .mrpack 文件
    Q_INVOKABLE void installFromFile(const QString &mrpackPath, const QString &instancePath);
    // 通过 Modrinth project id 下载并安装
    Q_INVOKABLE void installFromModrinthId(const QString &projectId, const QString &instancePath,
                                             const QString &gameVersion, const QString &loader);

signals:
    void busyChanged();
    void statusMessageChanged();
    void notify(const QString &m);
    void error(const QString &m);
    void progress(const QString &m);
    void installed(const QString &instancePath);

private:
    QNetworkAccessManager m_nam;
    QFile m_zip;
    bool m_busy = false;
    QString m_status;
    QString m_pendingInstance;

    void setStatus(const QString &s);
    void setBusy(bool b);
    void extractAndInstall(const QString &zipPath, const QString &instancePath);
    void downloadZipAndInstall(const QString &url, const QString &instancePath);
};

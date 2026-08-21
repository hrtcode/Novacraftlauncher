#pragma once

#include <QObject>
#include <QString>
#include <QStringList>
#include <QNetworkAccessManager>
#include <QFile>

// Adoptium JDK 自动下载器
//   API: https://api.adoptium.net/v3/binary/latest/{version}/ga/{os}/{arch}/jdk/normal
class JavaDownloader : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(qint64 bytesDownloaded READ bytesDownloaded NOTIFY bytesDownloadedChanged)
    Q_PROPERTY(qint64 bytesTotal READ bytesTotal NOTIFY bytesTotalChanged)
    Q_PROPERTY(QString targetPath READ targetPath NOTIFY targetPathChanged)

public:
    explicit JavaDownloader(QObject *parent = nullptr);
    ~JavaDownloader() override;

    bool busy() const { return m_busy; }
    qint64 bytesDownloaded() const { return m_done; }
    qint64 bytesTotal() const { return m_total; }
    QString targetPath() const { return m_target; }

    // 下载 17 (推荐) Windows x64 JDK
    Q_INVOKABLE void downloadAdoptium(int major = 17);

    // 内置缓存目录：%APPDATA%/NovaCraft/java/{version}/
    Q_INVOKABLE static QString defaultCacheDir();

signals:
    void busyChanged();
    void bytesDownloadedChanged();
    void bytesTotalChanged();
    void targetPathChanged();
    void progress(const QString &m);
    void error(const QString &m);
    void notify(const QString &m);
    void finished(const QString &javawPath);

private:
    QNetworkAccessManager m_nam;
    bool m_busy = false;
    qint64 m_done = 0;
    qint64 m_total = 0;
    QString m_target;
    QFile *m_file = nullptr;
    QNetworkReply *m_currentReply = nullptr;

    void startDownload(const QUrl &url, const QString &outPath);
    void onFinished();
};

#pragma once

#include <QObject>
#include <QString>
#include <QStringList>
#include <QQueue>
#include <QHash>
#include <QFile>
#include <QNetworkAccessManager>

// 通用资源下载器：
//   - 支持 hash 校验（SHA1）
//   - 并发限流（默认 8）
//   - 报告实时进度
class AssetDownloader : public QObject
{
    Q_OBJECT
    Q_PROPERTY(int activeJobs READ activeJobs NOTIFY activeJobsChanged)
    Q_PROPERTY(int totalJobs READ totalJobs NOTIFY totalJobsChanged)
    Q_PROPERTY(qint64 bytesDownloaded READ bytesDownloaded NOTIFY bytesDownloadedChanged)
    Q_PROPERTY(qint64 bytesTotal READ bytesTotal NOTIFY bytesTotalChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)

public:
    explicit AssetDownloader(QObject *parent = nullptr);
    ~AssetDownloader() override;

    int activeJobs() const { return m_active; }
    int totalJobs() const { return m_total; }
    qint64 bytesDownloaded() const { return m_done; }
    qint64 bytesTotal() const { return m_size; }
    bool busy() const { return !m_queue.isEmpty() || m_active > 0; }

    // 一次入队一批下载
    // baseDir 是所有 path 相对目录（如 .minecraft/versions/1.20.4/）
    //   每个 path 会拼接到 baseDir/ 后落到磁盘
    //  url: 真实下载 URL
    //  expectedSha1: 校验哈希（可空）
    Q_INVOKABLE void enqueueBatch(const QString &baseDir,
                                   const QStringList &paths,
                                   const QStringList &urls,
                                   const QStringList &expectedSha1s = {});

    // 把 Mojang 风格的资源 path 转为下载 URL
    // 形如 com/mojang/netty/1.20.4-.../netty-...-1.20.4.jar → maven 仓库
    Q_INVOKABLE static QString libraryUrlForPath(const QString &path);
    // 形如 ab/cd/abcd...  →  https://resources.download.minecraft.net/ab/cd/abcd...
    Q_INVOKABLE static QString assetUrlForHash(const QString &hash);

    Q_INVOKABLE void clear();
    Q_INVOKABLE void cancelAll();

signals:
    void activeJobsChanged();
    void totalJobsChanged();
    void bytesDownloadedChanged();
    void bytesTotalChanged();
    void busyChanged();
    void progress(const QString &m);
    void error(const QString &m);
    void notify(const QString &m);
    void batchFinished(int ok, int total);

private:
    struct Job {
        QString url;
        QString path;   // 相对 baseDir
        QString fullPath; // 绝对路径
        QString sha1;
    };

    QNetworkAccessManager m_nam;
    QQueue<Job> m_queue;
    int m_active = 0;
    int m_total = 0;
    int m_done = 0;
    qint64 m_size = 0;
    qint64 m_doneBytes = 0;
    const int kMaxConcurrent = 8;

    void startNext();
    void startJob(const Job &j);
    void onJobFinished(bool ok, qint64 size);
};

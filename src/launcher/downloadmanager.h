#pragma once

#include <QObject>
#include <QNetworkAccessManager>
#include <QQueue>
#include <QList>
#include <QHash>
#include <QFile>
#include <QTimer>
#include <QElapsedTimer>

class DownloadTask : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString id READ id CONSTANT)
    Q_PROPERTY(QString url READ url CONSTANT)
    Q_PROPERTY(QString destPath READ destPath CONSTANT)
    Q_PROPERTY(QString filename READ filename NOTIFY changed)
    Q_PROPERTY(qint64 totalBytes READ totalBytes NOTIFY changed)
    Q_PROPERTY(qint64 receivedBytes READ receivedBytes NOTIFY changed)
    Q_PROPERTY(int state READ state NOTIFY changed)
    Q_PROPERTY(QString errorString READ errorString NOTIFY changed)
    Q_PROPERTY(int activeConnections READ activeConnections NOTIFY changed)
    Q_PROPERTY(int parallelConnections READ parallelConnections CONSTANT)

public:
    enum State { Queued, Downloading, Paused, Completed, Failed, Cancelled };
    Q_ENUM(State)

    explicit DownloadTask(QObject *parent = nullptr) : QObject(parent) {}

    QString id() const { return m_id; }
    QString url() const { return m_url; }
    QString destPath() const { return m_destPath; }
    QString filename() const { return m_filename; }
    qint64  totalBytes() const { return m_totalBytes; }
    qint64  receivedBytes() const { return m_receivedBytes; }
    int     state() const { return m_state; }
    QString errorString() const { return m_errorString; }
    int     activeConnections() const { return m_activeConnections; }
    int     parallelConnections() const { return m_parallelConnections; }

    void setId(const QString &v)              { m_id = v; }
    void setUrl(const QString &v)             { m_url = v; }
    void setDestPath(const QString &v)        { m_destPath = v; }
    void setFilename(const QString &v)        { m_filename = v; emit changed(); }
    void setTotalBytes(qint64 v)              { m_totalBytes = v; emit changed(); }
    void setReceivedBytes(qint64 v)           { m_receivedBytes = v; emit changed(); }
    void setState(int v)                      { m_state = v; emit changed(); }
    void setErrorString(const QString &v)     { m_errorString = v; emit changed(); }
    void setActiveConnections(int v)          { m_activeConnections = v; emit changed(); }
    void setParallelConnections(int v)        { m_parallelConnections = v; }

    // 待分片区间（start, end inclusive）；end=-1 表示未知长度
    QList<QPair<qint64, qint64>> pendingRanges;

signals:
    void changed();

private:
    QString m_id;
    QString m_url;
    QString m_destPath;
    QString m_filename;
    qint64  m_totalBytes = 0;
    qint64  m_receivedBytes = 0;
    int     m_state = Queued;
    QString m_errorString;
    int     m_activeConnections = 0;
    int     m_parallelConnections = 8;   // 默认 8 段
};

class DownloadManager : public QObject
{
    Q_OBJECT
    Q_PROPERTY(int activeCount READ activeCount NOTIFY activeCountChanged)
    Q_PROPERTY(int totalCount  READ totalCount  NOTIFY totalCountChanged)
    Q_PROPERTY(double totalSpeed READ totalSpeed NOTIFY totalSpeedChanged)
    Q_PROPERTY(QList<QObject*> tasks READ tasksAsObjects NOTIFY tasksChanged)
    Q_PROPERTY(int maxParallel READ maxParallel WRITE setMaxParallel NOTIFY maxParallelChanged)

public:
    explicit DownloadManager(QObject *parent = nullptr);
    ~DownloadManager() override;

    int activeCount() const;
    int totalCount() const;
    double totalSpeed() const { return m_totalSpeed; }
    QList<QObject*> tasksAsObjects() const;

    int maxParallel() const { return m_maxParallel; }
    void setMaxParallel(int v);

    // enqueue: parallelConnections 控制这个文件拆几段并发下载
    Q_INVOKABLE QString enqueue(const QString &url,
                                const QString &destPath,
                                int parallelConnections = 8);
    Q_INVOKABLE void cancel(const QString &id);
    Q_INVOKABLE void pause(const QString &id);
    Q_INVOKABLE void resume(const QString &id);
    Q_INVOKABLE void retry(const QString &id);
    Q_INVOKABLE void clearCompleted();
    Q_INVOKABLE QObject* task(const QString &id) const;
    Q_INVOKABLE QString humanSize(qint64 bytes) const;
    Q_INVOKABLE QString humanSpeed(double bps) const;

signals:
    void activeCountChanged();
    void totalCountChanged();
    void totalSpeedChanged();
    void tasksChanged();
    void taskUpdated(const QString &id);
    void taskFinished(const QString &id, bool success);
    void maxParallelChanged();

private slots:
    void onReplyFinished();
    void onReadyRead();
    void tickSpeed();

private:
    struct Worker {
        QNetworkReply *reply = nullptr;
        QFile         *file  = nullptr;
        qint64         rangeStart = 0;
        qint64         rangeEnd   = 0;
        qint64         bytesWrittenInRange = 0;
        qint64         unflushedBytes = 0;   // 累计未 flush 字节
        QElapsedTimer  sinceStart;
    };

    // —— 任务调度 ——
    // 入口：HEAD 探测（拿 size + Accept-Ranges）
    void probeTask(const QString &taskId);
    // HEAD 完成后切分 range 并启动全部 range（不受 manager-wide 限流）
    void startAllRanges(const QString &taskId, qint64 totalBytes, bool acceptsRanges);
    // 启动单个 range
    void startRange(const QString &taskId, qint64 start, qint64 end);
    // 失败 / 取消 / 完成
    void failTask(const QString &id, const QString &err);
    void completeTask(const QString &id);

    // —— 工具 ——
    void emitTaskChanged(const QString &id);
    void recomputeAggregates();
    DownloadTask* findTask(const QString &id);

    // 根据文件大小智能决定 range 数
    static int chooseParallelForSize(qint64 bytes);

    QNetworkAccessManager m_nam;
    QHash<QString, DownloadTask*> m_tasks;        // owned
    QHash<QNetworkReply*, QString> m_replyToTask;
    QHash<QNetworkReply*, Worker>  m_replyWorker;
    QTimer m_speedTimer;
    double m_totalSpeed = 0.0;
    // m_maxParallel 现在表示"同时下载的文件数"（不是 range 数）
    int    m_maxParallel = 6;     // 默认 6 个 task 并行
    int    m_runningTasks = 0;    // 当前活跃 task 数
    // 速度计算：每个 task 的最近一次进度采样
    QHash<QString, qint64> m_lastSampleBytes;
    QHash<QString, QElapsedTimer> m_lastSampleTime;
};

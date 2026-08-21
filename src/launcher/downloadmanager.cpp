#include "downloadmanager.h"

#include <QNetworkRequest>
#include <QNetworkReply>
#include <QFileInfo>
#include <QDir>
#include <QUuid>
#include <QDateTime>
#include <QDebug>
#include <QtMath>
#include <algorithm>

namespace {
constexpr int kSpeedSampleMs = 500;
constexpr int kFlushThreshold = 256 * 1024;   // 256KB flush 一次 file 缓冲
constexpr int kMaxParallelMin = 1;
constexpr int kMaxParallelMax = 16;
}

DownloadManager::DownloadManager(QObject *parent)
    : QObject(parent)
{
    // 单个连接 30s 超时（不算 0 长度 = 不超时）
    m_nam.setTransferTimeout(30000);

    connect(&m_nam, &QNetworkAccessManager::finished,
            this, &DownloadManager::onReplyFinished);

    m_speedTimer.setInterval(kSpeedSampleMs);
    connect(&m_speedTimer, &QTimer::timeout,
            this, &DownloadManager::tickSpeed);
    m_speedTimer.start();
}

DownloadManager::~DownloadManager()
{
    for (auto it = m_replyToTask.begin(); it != m_replyToTask.end(); ++it) {
        if (it.key()) it.key()->abort();
    }
    qDeleteAll(m_tasks);
    m_tasks.clear();
}

int DownloadManager::activeCount() const
{
    int n = 0;
    for (auto *t : m_tasks) if (t->state() == DownloadTask::Downloading) ++n;
    return n;
}

int DownloadManager::totalCount() const
{
    return m_tasks.size();
}

QList<QObject*> DownloadManager::tasksAsObjects() const
{
    QList<QObject*> out;
    out.reserve(m_tasks.size());
    for (auto *t : m_tasks) out.append(t);
    return out;
}

void DownloadManager::setMaxParallel(int v)
{
    v = qBound(kMaxParallelMin, v, kMaxParallelMax);
    if (v == m_maxParallel) return;
    m_maxParallel = v;
    emit maxParallelChanged();
    // 不会主动开新 task：保持 m_runningTasks 自然衰减
}

DownloadTask* DownloadManager::findTask(const QString &id)
{
    return m_tasks.value(id, nullptr);
}

QString DownloadManager::enqueue(const QString &url, const QString &destPath, int parallel)
{
    const QString id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    auto *t = new DownloadTask(this);
    t->setId(id);
    t->setUrl(url);
    t->setDestPath(destPath);
    t->setFilename(QFileInfo(destPath).fileName());
    t->setState(DownloadTask::Queued);
    // 智能决定 range 数：clamp 到 [2, 16]
    int p = parallel;
    if (p < 2) p = 2;
    if (p > 16) p = 16;
    t->setParallelConnections(p);
    m_tasks.insert(id, t);
    emit tasksChanged();
    emit totalCountChanged();

    // 任务级限流：m_runningTasks < m_maxParallel 才启动
    if (m_runningTasks < m_maxParallel) {
        probeTask(id);
    }
    return id;
}

void DownloadManager::cancel(const QString &id)
{
    auto *t = findTask(id);
    if (!t) return;
    if (t->state() == DownloadTask::Completed) return;

    t->setState(DownloadTask::Cancelled);
    for (auto rit = m_replyToTask.begin(); rit != m_replyToTask.end(); ++rit) {
        if (rit.value() == id && rit.key()) rit.key()->abort();
    }
    QFile::remove(t->destPath());
    emitTaskChanged(id);
    recomputeAggregates();
}

void DownloadManager::pause(const QString &id)
{
    auto *t = findTask(id);
    if (!t) return;
    if (t->state() != DownloadTask::Downloading) return;
    t->setState(DownloadTask::Paused);
    for (auto rit = m_replyToTask.begin(); rit != m_replyToTask.end(); ++rit) {
        if (rit.value() == id && rit.key()) rit.key()->abort();
    }
    emitTaskChanged(id);
    recomputeAggregates();
}

void DownloadManager::resume(const QString &id)
{
    auto *t = findTask(id);
    if (!t || t->state() != DownloadTask::Paused) return;
    t->setState(DownloadTask::Queued);
    t->pendingRanges.clear();
    t->setReceivedBytes(0);
    t->setTotalBytes(0);
    if (m_runningTasks < m_maxParallel) {
        probeTask(id);
    }
    emitTaskChanged(id);
}

void DownloadManager::retry(const QString &id)
{
    auto *t = findTask(id);
    if (!t) return;
    if (t->state() == DownloadTask::Completed) return;
    t->setState(DownloadTask::Queued);
    t->setErrorString(QString());
    t->pendingRanges.clear();
    t->setReceivedBytes(0);
    t->setTotalBytes(0);
    if (m_runningTasks < m_maxParallel) {
        probeTask(id);
    }
    emitTaskChanged(id);
}

void DownloadManager::clearCompleted()
{
    bool changed = false;
    for (auto it = m_tasks.begin(); it != m_tasks.end(); ) {
        auto *t = it.value();
        if (t->state() == DownloadTask::Completed
            || t->state() == DownloadTask::Cancelled
            || t->state() == DownloadTask::Failed) {
            it = m_tasks.erase(it);
            t->deleteLater();
            changed = true;
        } else {
            ++it;
        }
    }
    if (changed) {
        emit tasksChanged();
        emit totalCountChanged();
        recomputeAggregates();
    }
}

QObject* DownloadManager::task(const QString &id) const
{
    return m_tasks.value(id, nullptr);
}

QString DownloadManager::humanSize(qint64 bytes) const
{
    if (bytes <= 0) return QStringLiteral("0 B");
    const char* units[] = {"B", "KB", "MB", "GB", "TB"};
    int u = 0;
    double v = static_cast<double>(bytes);
    while (v >= 1024.0 && u < 4) { v /= 1024.0; ++u; }
    return QString::number(v, 'f', u == 0 ? 0 : 1) + ' ' + units[u];
}

QString DownloadManager::humanSpeed(double bps) const
{
    return humanSize(static_cast<qint64>(bps)) + QStringLiteral("/s");
}

int DownloadManager::chooseParallelForSize(qint64 bytes)
{
    // 智能并发：小文件少分片，大文件多分片
    if (bytes <= 0)        return 4;
    if (bytes < 1  * 1024 * 1024)  return 4;   // < 1MB  → 4 段
    if (bytes < 10 * 1024 * 1024)  return 8;   // < 10MB → 8 段
    if (bytes < 50 * 1024 * 1024)  return 12;  // < 50MB → 12 段
    return 16;                                   // >=50MB → 16 段
}

void DownloadManager::probeTask(const QString &taskId)
{
    auto *t = findTask(taskId);
    if (!t) return;
    if (t->state() == DownloadTask::Paused
        || t->state() == DownloadTask::Completed
        || t->state() == DownloadTask::Failed
        || t->state() == DownloadTask::Cancelled) return;

    ++m_runningTasks;
    t->setState(DownloadTask::Downloading);

    QNetworkRequest req{QUrl(t->url())};
    req.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                     QNetworkRequest::NoLessSafeRedirectPolicy);
    req.setRawHeader("User-Agent", "NovaCraft/1.0");
    req.setRawHeader("Connection", "keep-alive");

    auto *reply = m_nam.head(req);
    m_replyToTask.insert(reply, taskId);
    connect(reply, &QNetworkReply::finished, this, [this, reply, taskId]() {
        if (reply->error() != QNetworkReply::NoError) {
            --m_runningTasks;
            failTask(taskId, reply->errorString());
            reply->deleteLater();
            m_replyToTask.remove(reply);
            // 启动下一个排队的 task
            for (auto *cand : std::as_const(m_tasks)) {
                if (cand->state() == DownloadTask::Queued && m_runningTasks < m_maxParallel) {
                    probeTask(cand->id());
                    break;
                }
            }
            return;
        }
        auto *t = findTask(taskId);
        if (!t) {
            --m_runningTasks;
            reply->deleteLater();
            m_replyToTask.remove(reply);
            return;
        }
        const qint64 length = reply->header(QNetworkRequest::ContentLengthHeader).toLongLong();
        const bool acceptsRanges =
            QString::compare(reply->rawHeader("Accept-Ranges"), "bytes",
                             Qt::CaseInsensitive) == 0;
        reply->deleteLater();
        m_replyToTask.remove(reply);
        // 注意：HEAD 不在 m_replyWorker，--m_runningTasks 不在这里
        // m_runningTasks 在 probeTask 已经 ++，整个 task 完成后才 --
        startAllRanges(taskId, length, acceptsRanges);
    });
}

void DownloadManager::startAllRanges(const QString &taskId, qint64 totalBytes, bool acceptsRanges)
{
    auto *t = findTask(taskId);
    if (!t) return;

    t->setTotalBytes(totalBytes);

    // 智能决定 range 数（如果 caller 没显式设过）
    int parts = t->parallelConnections();
    if (parts < 2) parts = chooseParallelForSize(totalBytes);
    if (totalBytes > 0 && acceptsRanges) {
        const qint64 chunk = totalBytes / parts;
        if (chunk < 64 * 1024) {
            // 段太小（< 64KB）反而慢，合并
            parts = qMax(2, int(totalBytes / (64 * 1024)));
        }
        for (int i = 0; i < parts; ++i) {
            qint64 s = chunk * i;
            qint64 e = (i == parts - 1) ? (totalBytes - 1) : (s + chunk - 1);
            t->pendingRanges.append({s, e});
        }
    } else {
        // 不支持 Range 或 0 长度：单 range
        t->pendingRanges.append({0, totalBytes > 0 ? totalBytes - 1 : -1});
    }

    // 预分配文件大小（避免多次扩展）
    QFileInfo fi(t->destPath());
    QDir().mkpath(fi.absolutePath());
    if (totalBytes > 0) {
        QFile f(t->destPath());
        if (f.open(QIODevice::WriteOnly)) {
            f.resize(totalBytes);
            f.close();
        }
    }

    emitTaskChanged(taskId);

    // 一次性启动所有 range —— **不再受 manager-wide 限流**！
    const auto ranges = t->pendingRanges;
    t->pendingRanges.clear();
    for (const auto &r : ranges) {
        startRange(taskId, r.first, r.second);
    }
}

void DownloadManager::startRange(const QString &taskId, qint64 start, qint64 end)
{
    auto *t = findTask(taskId);
    if (!t) return;
    if (t->state() == DownloadTask::Cancelled
        || t->state() == DownloadTask::Paused) return;

    QNetworkRequest req{QUrl(t->url())};
    req.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                     QNetworkRequest::NoLessSafeRedirectPolicy);
    req.setRawHeader("User-Agent", "NovaCraft/1.0");
    req.setRawHeader("Connection", "keep-alive");
    if (end > start) {
        req.setRawHeader("Range",
                         QStringLiteral("bytes=%1-%2").arg(start).arg(end).toUtf8());
    } else {
        // 服务器不返回 Content-Length（end == -1）：取消 Range
    }
    // 不显式设 Accept-Encoding：让 Qt 用默认行为（自动解压 gzip/deflate）
    auto *reply = m_nam.get(req);

    Worker w;
    w.rangeStart = start;
    w.rangeEnd = end;
    w.file = new QFile(t->destPath(), reply);
    if (!w.file->open(QIODevice::WriteOnly | QIODevice::Append)) {
        delete w.file;
        w.file = nullptr;
        failTask(taskId, QStringLiteral("cannot open %1: %2").arg(t->destPath(),
                                                                  QStringLiteral("open failed")));
        reply->deleteLater();
        return;
    }
    w.file->seek(start);
    w.sinceStart.start();

    m_replyToTask.insert(reply, taskId);
    m_replyWorker.insert(reply, w);

    t->setActiveConnections(t->activeConnections() + 1);

    connect(reply, &QNetworkReply::readyRead, this, &DownloadManager::onReadyRead);
}

void DownloadManager::onReadyRead()
{
    auto *reply = qobject_cast<QNetworkReply*>(sender());
    if (!reply) return;
    auto wit = m_replyWorker.find(reply);
    if (wit == m_replyWorker.end()) return;
    Worker &w = wit.value();

    const QByteArray chunk = reply->readAll();
    if (chunk.isEmpty()) return;

    if (w.file) {
        const qint64 wrote = w.file->write(chunk);
        if (wrote > 0) {
            w.bytesWrittenInRange += wrote;
            w.unflushedBytes += wrote;
            // 256KB flush 一次 file buffer（避免系统调用太频繁，又保证崩溃时不丢太多）
            if (w.unflushedBytes >= kFlushThreshold) {
                w.file->flush();
                w.unflushedBytes = 0;
            }
        }
    }

    auto tit = m_replyToTask.find(reply);
    if (tit == m_replyToTask.end()) return;
    auto *t = findTask(tit.value());
    if (!t) return;
    t->setReceivedBytes(t->receivedBytes() + chunk.size());
}

void DownloadManager::onReplyFinished()
{
    auto *reply = qobject_cast<QNetworkReply*>(sender());
    if (!reply) return;
    auto tit = m_replyToTask.find(reply);
    if (tit == m_replyToTask.end()) {
        // HEAD 探测或别的：直接清理
        reply->deleteLater();
        return;
    }
    const QString id = tit.value();
    auto *t = findTask(id);

    auto wit = m_replyWorker.find(reply);
    if (wit != m_replyWorker.end()) {
        Worker &w = wit.value();
        if (w.file) {
            w.file->flush();
            w.file->close();
            w.file->setParent(nullptr);
            delete w.file;
            w.file = nullptr;
        }
        m_replyWorker.erase(wit);
    }

    if (t) t->setActiveConnections(qMax(0, t->activeConnections() - 1));

    const bool noError = reply->error() == QNetworkReply::NoError;
    reply->deleteLater();
    m_replyToTask.remove(reply);

    if (!t) { recomputeAggregates(); return; }

    if (!noError) {
        if (t->state() == DownloadTask::Cancelled || t->state() == DownloadTask::Paused) {
            emitTaskChanged(id);
            recomputeAggregates();
            return;
        }
        failTask(id, reply ? reply->errorString() : QStringLiteral("network error"));
        --m_runningTasks;
        // 启动下一个排队的 task
        for (auto *cand : std::as_const(m_tasks)) {
            if (cand->state() == DownloadTask::Queued && m_runningTasks < m_maxParallel) {
                probeTask(cand->id());
                break;
            }
        }
        recomputeAggregates();
        return;
    }

    // 检查 task 是否完成
    if (t->activeConnections() == 0 && t->pendingRanges.isEmpty()) {
        // 全部 range 完成
        completeTask(id);
        --m_runningTasks;
        // 启动下一个排队的 task
        for (auto *cand : std::as_const(m_tasks)) {
            if (cand->state() == DownloadTask::Queued && m_runningTasks < m_maxParallel) {
                probeTask(cand->id());
                break;
            }
        }
    } else {
        emitTaskChanged(id);
    }
    recomputeAggregates();
}

void DownloadManager::failTask(const QString &id, const QString &err)
{
    auto *t = findTask(id);
    if (!t) return;
    t->setState(DownloadTask::Failed);
    t->setErrorString(err);
    QFile::remove(t->destPath());
    emit taskFinished(id, false);
}

void DownloadManager::completeTask(const QString &id)
{
    auto *t = findTask(id);
    if (!t) return;
    t->setState(DownloadTask::Completed);
    emit taskFinished(id, true);
}

void DownloadManager::emitTaskChanged(const QString &id)
{
    emit taskUpdated(id);
}

void DownloadManager::tickSpeed()
{
    // 简单的聚合速度：每 500ms 采样所有 task 的进度增量
    qint64 totalDelta = 0;
    for (auto *t : m_tasks) {
        if (t->state() != DownloadTask::Downloading) continue;
        const QString id = t->id();
        const qint64 cur = t->receivedBytes();
        const qint64 last = m_lastSampleBytes.value(id, cur);
        QElapsedTimer &tm = m_lastSampleTime[id];
        if (!tm.isValid()) {
            tm.start();
            m_lastSampleBytes[id] = cur;
            continue;
        }
        const qint64 dt = tm.elapsed();
        if (dt > 0) {
            totalDelta += (cur - last) * 1000 / dt;  // bytes/s
        }
        m_lastSampleBytes[id] = cur;
        tm.restart();
    }
    // 简单移动平均
    m_totalSpeed = m_totalSpeed * 0.6 + (totalDelta / 1.0) * 0.4;
    emit totalSpeedChanged();
    recomputeAggregates();
}

void DownloadManager::recomputeAggregates()
{
    emit activeCountChanged();
    emit tasksChanged();
}

#include "assetdownloader.h"

#include <QNetworkRequest>
#include <QNetworkReply>
#include <QFileInfo>
#include <QDir>
#include <QCryptographicHash>
#include <QStandardPaths>
#include <QUrl>
#include <QDebug>

AssetDownloader::AssetDownloader(QObject *parent) : QObject(parent) {}

AssetDownloader::~AssetDownloader() = default;

QString AssetDownloader::libraryUrlForPath(const QString &path)
{
    // Mojang 规则：/{group}/{artifact}/{version}/{artifact}-{version}.jar
    // 实际仓库: https://libraries.minecraft.net/...
    return "https://libraries.minecraft.net/" + path;
}

QString AssetDownloader::assetUrlForHash(const QString &hash)
{
    if (hash.length() < 4) return {};
    return QString("https://resources.download.minecraft.net/%1/%2")
            .arg(hash.left(2), hash);
}

void AssetDownloader::enqueueBatch(const QString &baseDir,
                                   const QStringList &paths,
                                   const QStringList &urls,
                                   const QStringList &expectedSha1s)
{
    if (paths.size() != urls.size()) {
        emit error("paths 与 urls 数量不一致");
        return;
    }
    QDir().mkpath(baseDir);
    for (int i = 0; i < paths.size(); ++i) {
        Job j;
        j.url = urls[i];
        j.path = paths[i];
        j.fullPath = QDir(baseDir).absoluteFilePath(paths[i]);
        j.sha1 = (i < expectedSha1s.size()) ? expectedSha1s[i] : QString();
        // 已存在且 hash 正确则跳过
        if (!j.sha1.isEmpty()) {
            QFile f(j.fullPath);
            if (f.exists() && f.size() > 0) {
                if (f.open(QIODevice::ReadOnly)) {
                    QCryptographicHash h(QCryptographicHash::Sha1);
                    h.addData(&f);
                    f.close();
                    if (h.result().toHex() == j.sha1.toLower()) {
                        ++m_done;
                        continue;
                    }
                }
            }
        } else if (QFile::exists(j.fullPath)) {
            ++m_done;
            continue;
        }
        m_queue.enqueue(j);
        ++m_total;
    }
    emit totalJobsChanged();
    emit busyChanged();
    for (int i = 0; i < kMaxConcurrent; ++i) startNext();
}

void AssetDownloader::startNext()
{
    while (m_active < kMaxConcurrent && !m_queue.isEmpty()) {
        startJob(m_queue.dequeue());
    }
}

void AssetDownloader::startJob(const Job &j)
{
    QNetworkRequest req{QUrl(j.url)};
    req.setRawHeader("User-Agent", "NovaCraft/1.0");
    req.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                     QNetworkRequest::NoLessSafeRedirectPolicy);

    QFileInfo fi(j.fullPath);
    QDir().mkpath(fi.absolutePath());

    QFile *f = new QFile(j.fullPath);
    if (!f->open(QIODevice::WriteOnly)) {
        delete f;
        emit error(QStringLiteral("无法写入 %1").arg(j.fullPath));
        onJobFinished(false, 0);
        return;
    }

    auto *reply = m_nam.get(req);
    ++m_active;
    emit activeJobsChanged();
    reply->setParent(nullptr);
    f->setParent(reply);

    connect(reply, &QNetworkReply::readyRead, this, [reply, f]() {
        f->write(reply->readAll());
    });
    connect(reply, &QNetworkReply::finished, this, [this, reply, f, j]() {
        f->close();
        const bool ok = reply->error() == QNetworkReply::NoError;
        qint64 size = 0;
        if (ok) {
            size = reply->bytesAvailable();
            // 校验 SHA1
            if (!j.sha1.isEmpty()) {
                QFile c(j.fullPath);
                if (c.open(QIODevice::ReadOnly)) {
                    QCryptographicHash h(QCryptographicHash::Sha1);
                    h.addData(&c);
                    c.close();
                    if (h.result().toHex() != j.sha1.toLower()) {
                        emit error(QStringLiteral("哈希校验失败: %1").arg(j.path));
                        f->remove();
                        reply->deleteLater();
                        onJobFinished(false, 0);
                        return;
                    }
                }
            }
            emit progress(QStringLiteral("✓ %1").arg(j.path));
        } else {
            f->remove();
            emit error(QStringLiteral("下载失败 %1: %2").arg(j.path, reply->errorString()));
        }
        f->deleteLater();
        reply->deleteLater();
        onJobFinished(ok, size);
    });
}

void AssetDownloader::onJobFinished(bool ok, qint64 size)
{
    --m_active;
    if (ok) {
        ++m_done;
        m_doneBytes += size;
        emit bytesDownloadedChanged();
    }
    emit activeJobsChanged();
    emit busyChanged();
    if (m_queue.isEmpty() && m_active == 0) {
        emit notify(QStringLiteral("下载完成 %1/%2").arg(m_done).arg(m_total));
        emit batchFinished(m_done, m_total);
    } else {
        startNext();
    }
}

void AssetDownloader::clear()
{
    cancelAll();
    m_total = 0;
    m_done = 0;
    m_doneBytes = 0;
    m_size = 0;
    emit totalJobsChanged();
    emit bytesDownloadedChanged();
    emit busyChanged();
}

void AssetDownloader::cancelAll()
{
    m_queue.clear();
    // 已经在跑的不主动 kill（reply 是 reply->deleteLater 控制）
}

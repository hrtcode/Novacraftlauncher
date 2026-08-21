#include "javadownloader.h"

#include <QNetworkRequest>
#include <QNetworkReply>
#include <QStandardPaths>
#include <QDir>
#include <QFileInfo>
#include <QDebug>
#include <QProcess>
#include <QTimer>

JavaDownloader::JavaDownloader(QObject *parent) : QObject(parent) {}

JavaDownloader::~JavaDownloader() = default;

QString JavaDownloader::defaultCacheDir()
{
    const QString base = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    return QDir(base).filePath("java");
}

void JavaDownloader::downloadAdoptium(int major)
{
    if (m_busy) return;
    // https://api.adoptium.net/v3/binary/latest/{feature_version}/ga/{os}/{arch}/jdk/{image_type}
    const QString url = QString(
        "https://api.adoptium.net/v3/binary/latest/%1/ga/windows/x64/jdk/hotspot?format=zip")
        .arg(major);
    const QString outDir = QDir(defaultCacheDir()).filePath(QString::number(major));
    QDir().mkpath(outDir);
    const QString outPath = QDir(outDir).filePath("jdk.zip");
    startDownload(QUrl(url), outPath);
}

void JavaDownloader::startDownload(const QUrl &url, const QString &outPath)
{
    if (m_file) { m_file->close(); delete m_file; m_file = nullptr; }
    m_target = outPath;
    emit targetPathChanged();
    QFileInfo fi(outPath);
    QDir().mkpath(fi.absolutePath());
    m_file = new QFile(outPath, this);
    if (!m_file->open(QIODevice::WriteOnly)) {
        emit error("无法写入 JDK 文件");
        delete m_file; m_file = nullptr;
        return;
    }
    QNetworkRequest req{url};
    req.setRawHeader("User-Agent", "NovaCraft/1.0");
    req.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                     QNetworkRequest::NoLessSafeRedirectPolicy);
    auto *reply = m_nam.get(req);
    m_currentReply = reply;
    m_busy = true;
    emit busyChanged();
    m_done = 0;
    m_total = 0;
    emit bytesDownloadedChanged();

    connect(reply, &QNetworkReply::readyRead, this, [this, reply]() {
        if (m_file) m_file->write(reply->readAll());
    });
    connect(reply, &QNetworkReply::downloadProgress,
            this, [this](qint64 d, qint64 t) {
        m_done = d; m_total = t;
        emit bytesDownloadedChanged();
        emit progress(QStringLiteral("JDK: %1 / %2 MB")
                      .arg(d / 1024 / 1024)
                      .arg(t / 1024 / 1024));
    });
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        m_file->close();
        const bool ok = reply->error() == QNetworkReply::NoError;
        reply->deleteLater();
        m_currentReply = nullptr;
        m_busy = false;
        emit busyChanged();
        if (ok) {
            emit notify("JDK 下载完成，开始解压");
            // 用 PowerShell 解压 zip（Windows 自带）
            const QString outDir = QFileInfo(m_target).absolutePath();
            QProcess::execute("powershell",
                QStringList() << "-NoProfile" << "-Command"
                << QString("Expand-Archive -Path '%1' -DestinationPath '%2' -Force")
                   .arg(m_target, outDir));
            emit finished(outDir);
        } else {
            emit error(QStringLiteral("JDK 下载失败: %1").arg(reply->errorString()));
        }
        delete m_file; m_file = nullptr;
    });
}

void JavaDownloader::onFinished() {}

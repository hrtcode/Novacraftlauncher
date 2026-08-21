#include "modpackinstaller.h"
#include "assetdownloader.h"

#include <QNetworkRequest>
#include <QNetworkReply>
#include <QFileInfo>
#include <QDir>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QStandardPaths>
#include <QDebug>
#include <memory>
#include <QProcess>
#include <QUrlQuery>

ModpackInstaller::ModpackInstaller(QObject *parent) : QObject(parent) {}
ModpackInstaller::~ModpackInstaller() = default;

void ModpackInstaller::setStatus(const QString &s)
{
    if (m_status == s) return;
    m_status = s;
    emit statusMessageChanged();
}

void ModpackInstaller::setBusy(bool b)
{
    if (m_busy == b) return;
    m_busy = b;
    emit busyChanged();
}

void ModpackInstaller::installFromFile(const QString &mrpackPath, const QString &instancePath)
{
    if (m_busy) return;
    if (!QFile::exists(mrpackPath)) {
        emit error("整合包文件不存在");
        return;
    }
    setBusy(true);
    setStatus(QStringLiteral("正在解压 %1 ...").arg(QFileInfo(mrpackPath).fileName()));
    extractAndInstall(mrpackPath, instancePath);
}

void ModpackInstaller::extractAndInstall(const QString &zipPath, const QString &instancePath)
{
    // 1) 解压到临时目录
    const QString tmp = QDir::tempPath() + "/ncl_mrpack_" + QString::number(QDateTime::currentMSecsSinceEpoch());
    QDir().mkpath(tmp);
    // 用系统 tar.exe（Windows 10 1803+ 内置）解压 zip
    QProcess::execute("tar", QStringList() << "-xf" << zipPath << "-C" << tmp);
    if (!QFile::exists(QDir(tmp).filePath("modrinth.index.json"))) {
        emit error("解压整合包失败（可能不是 zip）");
        setBusy(false);
        return;
    }
    // 2) 读 modrinth.index.json
    const QString indexPath = QDir(tmp).filePath("modrinth.index.json");
    QFile idx(indexPath);
    if (!idx.open(QIODevice::ReadOnly)) {
        emit error("整合包缺少 modrinth.index.json");
        setBusy(false);
        return;
    }
    const QJsonDocument doc = QJsonDocument::fromJson(idx.readAll());
    idx.close();
    if (!doc.isObject()) { emit error("index 格式错误"); setBusy(false); return; }
    const QJsonObject root = doc.object();
    const QJsonArray files = root.value("files").toArray();

    // 3) 把 overrides/ 拷贝到 instance
    const QString overridesSrc = QDir(tmp).filePath("overrides");
    if (QDir(overridesSrc).exists()) {
        QDir d(instancePath);
        d.mkpath(".");
        const QStringList cmd = QStringList() << "/C" << "xcopy" << "/E" << "/I" << "/Y"
                                                << overridesSrc << instancePath;
        QProcess::execute("cmd", cmd);
    }

    // 4) 入队所有要下载的文件
    QStringList paths, urls, hashes;
    for (const auto &v : files) {
        const QJsonObject f = v.toObject();
        const bool clientOnly = f.value("env").toObject().value("client").toString() == "unsupported";
        if (clientOnly) continue;
        paths << f.value("path").toString();
        urls  << f.value("downloads").toArray().first().toString();
        hashes<< f.value("hashes").toObject().value("sha1").toString();
    }
    if (paths.isEmpty()) {
        emit notify("整合包无文件需要下载");
        emit installed(instancePath);
        setBusy(false);
        setStatus("整合包已安装");
        return;
    }
    m_pendingInstance = instancePath;
    auto *dl = new AssetDownloader(this);
    connect(dl, &AssetDownloader::batchFinished, this, [this, dl, instancePath](int ok, int total) {
        Q_UNUSED(ok); Q_UNUSED(total);
        dl->deleteLater();
        emit installed(instancePath);
        setBusy(false);
        setStatus("整合包已安装");
    });
    connect(dl, &AssetDownloader::error, this, &ModpackInstaller::error);
    connect(dl, &AssetDownloader::notify, this, &ModpackInstaller::notify);
    connect(dl, &AssetDownloader::progress,this, &ModpackInstaller::progress);
    dl->enqueueBatch(instancePath, paths, urls, hashes);
    setStatus(QStringLiteral("下载 %1 个文件...").arg(paths.size()));
}

void ModpackInstaller::installFromModrinthId(const QString &projectId, const QString &instancePath,
                                              const QString &gameVersion, const QString &loader)
{
    if (m_busy) return;
    setBusy(true);
    setStatus(QStringLiteral("查找 %1 的最新版本...").arg(projectId));

    // 拉 project 的 version 列表
    QUrl url(QString("https://api.modrinth.com/v2/project/%1/version").arg(projectId));
    QUrlQuery q;
    if (!gameVersion.isEmpty()) q.addQueryItem("game_versions", QString("[\"%1\"]").arg(gameVersion));
    if (!loader.isEmpty())      q.addQueryItem("loaders", QString("[\"%1\"]").arg(loader));
    url.setQuery(q);
    QNetworkRequest req{url};
    req.setRawHeader("User-Agent", "NovaCraft/1.0");
    auto *reply = m_nam.get(req);
    connect(reply, &QNetworkReply::finished, this, [this, reply, projectId, instancePath]() {
        reply->deleteLater();
        if (reply->error() != QNetworkReply::NoError) { emit error(reply->errorString()); setBusy(false); return; }
        const QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
        const QJsonArray arr = doc.array();
        if (arr.isEmpty()) { emit error("找不到合适的整合包版本"); setBusy(false); return; }
        const QJsonObject v = arr.first().toObject();
        const QJsonArray files = v.value("files").toArray();
        if (files.isEmpty()) { emit error("整合包无文件"); setBusy(false); return; }
        const QString dlUrl = files.first().toObject().value("url").toString();
        downloadZipAndInstall(dlUrl, instancePath);
    });
}

void ModpackInstaller::downloadZipAndInstall(const QString &url, const QString &instancePath)
{
    setStatus("正在下载整合包...");
    QNetworkRequest req{QUrl(url)};
    req.setRawHeader("User-Agent", "NovaCraft/1.0");
    auto *reply = m_nam.get(req);
    const QString outPath = QDir::tempPath() + "/ncl_mrpack_" + QString::number(QDateTime::currentMSecsSinceEpoch()) + ".mrpack";
    auto *file = new QFile(outPath);
    file->open(QIODevice::WriteOnly);
    connect(reply, &QNetworkReply::readyRead, this, [file, reply]() {
        file->write(reply->readAll());
    });
    connect(reply, &QNetworkReply::finished, this, [this, file, reply, outPath, instancePath]() {
        file->close();
        const bool ok = reply->error() == QNetworkReply::NoError;
        reply->deleteLater();
        if (!ok) { file->remove(); emit error(reply->errorString()); setBusy(false); return; }
        file->deleteLater();
        extractAndInstall(outPath, instancePath);
    });
}

#include "easytiermanager.h"

#include <QCoreApplication>
#include <QStandardPaths>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QProcessEnvironment>
#include <QRandomGenerator>
#include <QRegularExpression>
#include <QSettings>
#include <QDateTime>
#include <QDebug>

namespace {
constexpr int kRefreshIntervalMs = 5000;
constexpr int kLogLineCap = 200;
}

EasyTierManager::EasyTierManager(QObject *parent) : QObject(parent)
{
    // 默认公共节点
    m_peerServers << "tcp://public.easytier.cn:11010"
                  << "udp://public.easytier.cn:11010"
                  << "tcp://et.sh.su:11010"
                  << "udp://et.sh.su:11010"
                  << "tcp://et-prod.bond:11010"
                  << "udp://et-prod.bond:11010"
                  << "tcp://easy.tier.run:11010"
                  << "udp://easy.tier.run:11010"
                  << "tcp://m.easytier.lol:11010"
                  << "udp://m.easytier.lol:11010"
                  << "tcp://node1.et.hsfzxz.top:11010"
                  << "udp://node1.et.hsfzxz.top:11010"
                  << "tcp://et.sbwwf.cn:11010"
                  << "udp://et.sbwwf.cn:11010"
                  << "tcp://public-easytier.liuliyuan.net:11010"
                  << "udp://public-easytier.liuliyuan.net:11010";
    m_networkName = "NovaCraftRoom";
    m_networkSecret = QString::number(QRandomGenerator::global()->bounded(100000, 999999));
    m_roomCode = m_networkSecret;

    connect(&m_proc, &QProcess::readyReadStandardOutput, this, [this]() {
        const QByteArray d = m_proc.readAllStandardOutput();
        appendLog(QString::fromLocal8Bit(d));
    });
    connect(&m_proc, &QProcess::readyReadStandardError, this, [this]() {
        const QByteArray d = m_proc.readAllStandardError();
        appendLog(QString::fromLocal8Bit(d));
    });
    connect(&m_proc, &QProcess::errorOccurred, this, [this](QProcess::ProcessError) {
        appendLog(QStringLiteral("[EasyTier] 进程错误"));
    });
    connect(&m_proc, &QProcess::started, this, [this]() {
        m_status = QStringLiteral("正在连接...");
        emit runningChanged();
        emit statusChanged();
        emit notify(QStringLiteral("EasyTier 核心已启动"));
    });
    connect(&m_proc, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, [this](int code, QProcess::ExitStatus) {
        m_status = QStringLiteral("已断开 (code=%1)").arg(code);
        emit runningChanged();
        emit statusChanged();
        emit notify(QStringLiteral("EasyTier 已退出"));
    });

    m_refreshTimer.setInterval(kRefreshIntervalMs);
    connect(&m_refreshTimer, &QTimer::timeout, this, &EasyTierManager::refreshPeers);

    detectEasytier();
    loadSettings();
}

EasyTierManager::~EasyTierManager()
{
    if (m_proc.state() != QProcess::NotRunning) {
        m_proc.kill();
        m_proc.waitForFinished(1500);
    }
}

void EasyTierManager::setNetworkName(const QString &v)
{
    if (m_networkName == v) return;
    m_networkName = v;
    emit networkChanged();
    saveSettings();
}

void EasyTierManager::setNetworkSecret(const QString &v)
{
    if (m_networkSecret == v) return;
    m_networkSecret = v;
    m_roomCode = v;
    emit networkChanged();
    saveSettings();
}

void EasyTierManager::setPeerServers(const QStringList &v)
{
    if (m_peerServers == v) return;
    m_peerServers = v;
    emit networkChanged();
    saveSettings();
}

void EasyTierManager::setEasytierPath(const QString &v)
{
    if (m_easytierPath == v) return;
    m_easytierPath = v;
    m_easytierCliPath = v;
    m_easytierCliPath.replace("easytier-core", "easytier-cli");
    emit easytierPathChanged();
    saveSettings();
}

void EasyTierManager::detectEasytier()
{
    const QStringList candidates = {
        QCoreApplication::applicationDirPath() + "/easytier/easytier-core.exe",
        QCoreApplication::applicationDirPath() + "/tools/easytier/easytier-core.exe",
        QCoreApplication::applicationDirPath() + "/easytier-core.exe",
        "C:/Program Files/EasyTier/easytier-core.exe",
        "C:/EasyTier/easytier-core.exe",
        "/usr/local/bin/easytier-core",
        "/usr/bin/easytier-core"
    };
    for (const QString &c : candidates) {
        if (QFile::exists(c)) {
            setEasytierPath(c);
            return;
        }
    }
    appendLog(QStringLiteral("[EasyTier] 未找到 easytier-core，请手动指定路径"));
}

bool EasyTierManager::isInstalled() const
{
    return !m_easytierPath.isEmpty() && QFile::exists(m_easytierPath);
}

void EasyTierManager::ensureEasytier()
{
    if (m_easytierPath.isEmpty() || !QFile::exists(m_easytierPath)) {
        emit error(QStringLiteral("未找到 easytier-core.exe，请先在「设置」中指定路径"));
    }
}

void EasyTierManager::start()
{
    if (running()) {
        emit notify(QStringLiteral("EasyTier 已在运行"));
        return;
    }
    ensureEasytier();
    if (m_easytierPath.isEmpty() || !QFile::exists(m_easytierPath)) {
        m_status = QStringLiteral("缺少 easytier-core");
        emit statusChanged();
        return;
    }
    if (m_networkName.isEmpty() || m_networkSecret.isEmpty()) {
        emit error(QStringLiteral("请先填写网络名与密钥"));
        return;
    }

    QStringList args;
    args << "--network-name" << m_networkName
         << "--network-secret" << m_networkSecret;
    for (const QString &p : m_peerServers) {
        if (!p.trimmed().isEmpty())
            args << "--peers" << p.trimmed();
    }
    args << "--rpc-portal" << "127.0.0.1:15888";

    appendLog(QStringLiteral("[EasyTier] 启动: %1 %2")
              .arg(m_easytierPath, args.join(' ')));
    m_proc.setProgram(m_easytierPath);
    m_proc.setArguments(args);
    m_proc.start();
    m_refreshTimer.start();
}

void EasyTierManager::stop()
{
    if (!running()) {
        m_status = QStringLiteral("未连接");
        emit statusChanged();
        return;
    }
    m_refreshTimer.stop();
    m_proc.terminate();
    if (!m_proc.waitForFinished(2000)) m_proc.kill();
    clearPeers();
    m_localIp.clear();
    emit peersChanged();
    m_status = QStringLiteral("已断开");
    emit statusChanged();
}

void EasyTierManager::refreshPeers()
{
    if (!running()) return;
    runCliCommand("peer", [this](const QString &out) { parsePeerInfo(out); });
    runCliCommand("node", [this](const QString &out) { parseNodeInfo(out); });
}

void EasyTierManager::generateRoomCode()
{
    const int a = QRandomGenerator::global()->bounded(1000, 9999);
    const int b = QRandomGenerator::global()->bounded(1000, 9999);
    m_roomCode = QStringLiteral("%1-%2").arg(a).arg(b);
    setNetworkSecret(m_roomCode);
    appendLog(QStringLiteral("[EasyTier] 已生成新房间码: %1").arg(m_roomCode));
}

QString EasyTierManager::connectionString() const
{
    return QStringLiteral("NCL://%1/%2").arg(m_networkName, m_networkSecret);
}

void EasyTierManager::runCliCommand(const QString &sub,
                                    std::function<void(const QString&)> onResult)
{
    if (m_easytierCliPath.isEmpty() || !QFile::exists(m_easytierCliPath)) {
        onResult(m_logBuf);
        return;
    }
    QProcess *p = new QProcess(this);
    p->setProgram(m_easytierCliPath);
    p->setArguments(QStringList() << sub);
    p->setProcessChannelMode(QProcess::MergedChannels);
    connect(p, &QProcess::finished, this, [p, onResult](int, QProcess::ExitStatus) {
        onResult(QString::fromLocal8Bit(p->readAll()));
        p->deleteLater();
    });
    p->start();
}

void EasyTierManager::parseNodeInfo(const QString &text)
{
    static const QRegularExpression rxIpv4(R"((\d{1,3}(?:\.\d{1,3}){3}))");
    static const QRegularExpression rxHostname(R"(Hostname\s*\|\s*(\S+))");
    const auto m1 = rxIpv4.match(text);
    const auto m2 = rxHostname.match(text);
    if (m1.hasMatch()) m_localIp = m1.captured(1);
    QString host = m2.hasMatch() ? m2.captured(1) : QString();
    if (!m_localIp.isEmpty()) {
        bool found = false;
        for (auto *p : m_peers) {
            if (p->isLocal()) {
                p->setIpv4(m_localIp);
                if (!host.isEmpty()) p->setHostname(host);
                found = true;
            }
        }
        if (!found) {
            auto *p = new EasyTierPeer(this);
            p->setLocal(true);
            p->setIpv4(m_localIp);
            p->setHostname(host);
            p->setTunnel("Local");
            m_peers.append(p);
            m_qmlPeers.append(p);
        }
    }
    m_status = QStringLiteral("已连接 · %1").arg(m_localIp);
    emit statusChanged();
    emit peersChanged();
}

void EasyTierManager::parsePeerInfo(const QString &text)
{
    QStringList lines = text.split('\n', Qt::SkipEmptyParts);
    for (int i = 0; i < m_peers.size(); ) {
        if (!m_peers[i]->isLocal()) {
            m_peers[i]->deleteLater();
            m_peers.removeAt(i);
            m_qmlPeers.removeAt(i);
        } else ++i;
    }
    static const QRegularExpression pipeSep(R"(\s*\|\s*)");
    for (const QString &line : lines) {
        if (!line.contains('|')) continue;
        if (line.contains("---") || line.contains("ipv4")) continue;
        const QStringList parts = line.split(pipeSep, Qt::SkipEmptyParts);
        if (parts.size() < 4) continue;
        auto *p = new EasyTierPeer(this);
        p->setIpv4(parts.value(0).trimmed());
        p->setHostname(parts.value(1).trimmed());
        p->setCost(parts.value(2).toDouble());
        p->setLatencyMs(parts.value(3).toDouble());
        if (parts.size() > 4) p->setLoss(parts.value(4).toDouble());
        if (parts.size() > 5) p->setTunnel(parts.value(5).trimmed());
        if (parts.size() > 6) p->setNat(parts.value(6).trimmed());
        m_peers.append(p);
        m_qmlPeers.append(p);
    }
    emit peersChanged();
}

void EasyTierManager::clearPeers()
{
    qDeleteAll(m_peers);
    m_peers.clear();
    m_qmlPeers.clear();
    emit peersChanged();
}

void EasyTierManager::setStatus(const QString &s)
{
    if (m_status == s) return;
    m_status = s;
    emit statusChanged();
}

void EasyTierManager::setAdminRequired(bool v)
{
    if (m_adminRequired == v) return;
    m_adminRequired = v;
    emit adminRequiredChanged();
}

void EasyTierManager::appendLog(const QString &line)
{
    const QString trimmed = line.trimmed();
    if (trimmed.isEmpty()) return;
    m_logBuf += trimmed + "\n";
    m_logLines.append(trimmed);
    if (m_logLines.size() > kLogLineCap)
        m_logLines.remove(0, m_logLines.size() - kLogLineCap);
    emit logTextChanged();
}

void EasyTierManager::saveSettings()
{
    QSettings s;
    s.beginGroup("EasyTier");
    s.setValue("networkName", m_networkName);
    s.setValue("networkSecret", m_networkSecret);
    s.setValue("peerServers", m_peerServers);
    s.setValue("easytierPath", m_easytierPath);
    s.endGroup();
}

void EasyTierManager::loadSettings()
{
    QSettings s;
    s.beginGroup("EasyTier");
    if (s.contains("networkName"))  m_networkName = s.value("networkName").toString();
    if (s.contains("networkSecret")) m_networkSecret = s.value("networkSecret").toString();
    if (s.contains("peerServers"))  m_peerServers = s.value("peerServers").toStringList();
    if (s.contains("easytierPath")) setEasytierPath(s.value("easytierPath").toString());
    s.endGroup();
    m_roomCode = m_networkSecret;
    emit networkChanged();
}

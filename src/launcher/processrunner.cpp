#include "processrunner.h"

#include <QFileInfo>
#include <QDebug>

ProcessRunner::ProcessRunner(QObject *parent) : QObject(parent)
{
    connect(&m_proc, &QProcess::readyReadStandardOutput,
            this, [this]() {
        const QByteArray data = m_proc.readAllStandardOutput();
        const QList<QByteArray> lines = data.split('\n');
        for (const QByteArray &line : lines) {
            const QString s = QString::fromLocal8Bit(line).trimmed();
            if (s.isEmpty()) continue;
            m_lastLine = s;
            emit lastLogLineChanged();
            emit logLine(s);
        }
    });
    connect(&m_proc, &QProcess::readyReadStandardError,
            this, [this]() {
        const QByteArray data = m_proc.readAllStandardError();
        const QList<QByteArray> lines = data.split('\n');
        for (const QByteArray &line : lines) {
            const QString s = QString::fromLocal8Bit(line).trimmed();
            if (s.isEmpty()) continue;
            m_lastLine = s;
            emit lastLogLineChanged();
            emit logLine(s);
        }
    });
    connect(&m_proc, &QProcess::errorOccurred, this, [this](QProcess::ProcessError e) {
        emit notify(QStringLiteral("Process error: %1").arg(int(e)));
    });
    connect(&m_proc, &QProcess::started,
            this, &ProcessRunner::runningChanged);
    connect(&m_proc, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, [this](int code, QProcess::ExitStatus) {
        emit exited(code);
        emit runningChanged();
    });
}

void ProcessRunner::start(const QString &javaPath, const QStringList &args, const QString &workingDir)
{
    if (running()) {
        emit notify(QStringLiteral("A game is already running"));
        return;
    }
    if (!QFileInfo::exists(javaPath)) {
        emit notify(QStringLiteral("Java not found at %1").arg(javaPath));
        return;
    }
    m_proc.setProgram(javaPath);
    m_proc.setArguments(args);
    m_proc.setWorkingDirectory(workingDir);
    m_proc.start();
    emit runningChanged();
}

void ProcessRunner::stop()
{
    if (!running()) return;
    m_proc.terminate();
    if (!m_proc.waitForFinished(3000)) m_proc.kill();
}

void ProcessRunner::sendCommand(const QString &line)
{
    if (!running()) return;
    m_proc.write(line.toLocal8Bit() + '\n');
}

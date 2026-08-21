#pragma once

#include <QObject>
#include <QProcess>

class ProcessRunner : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool running READ running NOTIFY runningChanged)
    Q_PROPERTY(QString lastLogLine READ lastLogLine NOTIFY lastLogLineChanged)

public:
    explicit ProcessRunner(QObject *parent = nullptr);
    bool running() const { return m_proc.state() != QProcess::NotRunning; }
    QString lastLogLine() const { return m_lastLine; }

    Q_INVOKABLE void start(const QString &javaPath,
                           const QStringList &args,
                           const QString &workingDir);
    Q_INVOKABLE void stop();
    Q_INVOKABLE void sendCommand(const QString &line);

signals:
    void runningChanged();
    void lastLogLineChanged();
    void logLine(const QString &line);
    void exited(int code);
    void notify(const QString &message);

private:
    QProcess m_proc;
    QString  m_lastLine;
};

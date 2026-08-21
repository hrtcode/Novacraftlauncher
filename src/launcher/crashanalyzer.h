#pragma once

#include <QObject>
#include <QString>
#include <QStringList>
#include <QList>
#include <QDateTime>

class CrashFinding : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString type READ type CONSTANT)
    Q_PROPERTY(QString module READ module CONSTANT)
    Q_PROPERTY(QString message READ message CONSTANT)
    Q_PROPERTY(QString suggestion READ suggestion CONSTANT)
    Q_PROPERTY(int severity READ severity CONSTANT)
public:
    explicit CrashFinding(QObject *parent = nullptr) : QObject(parent) {}
    QString m_type, m_module, m_message, m_suggestion;
    int m_severity = 0; // 0=info 1=warn 2=error
    QString type() const { return m_type; }
    QString module() const { return m_module; }
    QString message() const { return m_message; }
    QString suggestion() const { return m_suggestion; }
    int severity() const { return m_severity; }
};

class CrashAnalyzer : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QList<QObject*> findings READ findingsAsObjects NOTIFY findingsChanged)
    Q_PROPERTY(QString summary READ summary NOTIFY findingsChanged)
    Q_PROPERTY(QString crashFilePath READ crashFilePath NOTIFY crashFilePathChanged)

public:
    explicit CrashAnalyzer(QObject *parent = nullptr);

    QList<QObject*> findingsAsObjects() const { return m_qml; }
    QString summary() const { return m_summary; }
    QString crashFilePath() const { return m_path; }

    Q_INVOKABLE void analyze(const QString &crashFilePath);
    Q_INVOKABLE void analyzeLatest();
    Q_INVOKABLE QStringList listCrashFiles() const;

signals:
    void findingsChanged();
    void crashFilePathChanged();
    void notify(const QString &m);
    void error(const QString &m);

private:
    QList<CrashFinding*> m_findings;
    QList<QObject*> m_qml;
    QString m_summary;
    QString m_path;
    void addFinding(const QString &type, const QString &module,
                    const QString &msg, const QString &suggestion, int sev);
    void analyzeText(const QString &text);
};

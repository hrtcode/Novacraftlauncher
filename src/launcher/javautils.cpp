#include "javautils.h"

#include <QStandardPaths>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QProcess>
#include <QRegularExpression>
#include <QDebug>

JavaUtils::JavaUtils(QObject *parent) : QObject(parent) { scan(); }

void JavaUtils::scan()
{
    m_found.clear();

    // 1) JAVA_HOME
    const QByteArray env = qgetenv("JAVA_HOME");
    if (!env.isEmpty()) {
        QString java = QDir(QString::fromLocal8Bit(env)).filePath(
            QStringLiteral("bin/java"));
        java = QDir::toNativeSeparators(java);
#ifdef Q_OS_WIN
        java += ".exe";
#endif
        if (QFile::exists(java)) m_found << java;
    }

    // 2) Standard PATH lookup
    const QString pathVar = qEnvironmentVariable("PATH");
    const QStringList paths = pathVar.split(QDir::listSeparator(), Qt::SkipEmptyParts);
    for (const QString &p : paths) {
        QString candidate = QDir(p).filePath(QStringLiteral("java"));
#ifdef Q_OS_WIN
        candidate += ".exe";
#endif
        if (QFile::exists(candidate) && !m_found.contains(candidate)) {
            m_found << QDir::toNativeSeparators(candidate);
        }
    }

    // 3) Common install locations
    const QStringList roots = {
        "C:/Program Files/Java",
        "C:/Program Files/Eclipse Adoptium",
        "C:/Program Files/Microsoft",
        "C:/Program Files/Zulu",
        "/Library/Java/JavaVirtualMachines",
        "/usr/lib/jvm"
    };
    for (const QString &root : roots) {
        QDir d(root);
        if (!d.exists()) continue;
        const QFileInfoList entries =
            d.entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot);
        for (const QFileInfo &info : entries) {
            QString candidate = info.absoluteFilePath() + "/bin/java";
#ifdef Q_OS_WIN
            candidate += ".exe";
#endif
            if (QFile::exists(candidate) && !m_found.contains(candidate)) {
                m_found << QDir::toNativeSeparators(candidate);
            }
        }
    }

    if (m_current.isEmpty() && !m_found.isEmpty()) m_current = m_found.first();
    emit foundChanged();
    emit currentChanged();
    emit notify(QStringLiteral("Found %1 Java installation(s)").arg(m_found.size()));
}

void JavaUtils::setCurrent(const QString &path)
{
    if (m_current == path) return;
    m_current = path;
    emit currentChanged();
}

QString JavaUtils::pickRecommended(const QString &mcVersion) const
{
    // 1.17+ → Java 17; older → Java 8. We don't run the actual binary here,
    // we just give the UI a sensible default selection.
    int major = 0;
    const QRegularExpression re("^1\\.(\\d+)");
    const QRegularExpressionMatch m = re.match(mcVersion);
    if (m.hasMatch()) major = m.captured(1).toInt();

    for (const QString &candidate : m_found) {
        // Cheap heuristic: prefer paths whose parent directory mentions "17" or "21".
        const QString hint = candidate.toLower();
        if (major >= 17) {
            if (hint.contains("17") || hint.contains("21") || hint.contains("jdk-17")
                || hint.contains("jdk-21") || hint.contains("temurin-17")
                || hint.contains("temurin-21")) {
                return candidate;
            }
        } else {
            if (hint.contains("1.8") || hint.contains("8") || hint.contains("jdk-8")
                || hint.contains("jdk1.8")) {
                return candidate;
            }
        }
    }
    return m_current.isEmpty() && !m_found.isEmpty() ? m_found.first() : m_current;
}

QString JavaUtils::defaultJavaPath() const
{
    if (!m_current.isEmpty()) return m_current;
    if (!m_found.isEmpty()) return m_found.first();
    return QStringLiteral("java");
}

#include "screenshotmanager.h"

#include <QStandardPaths>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QDateTime>
#include <QRandomGenerator>

ScreenshotManager::ScreenshotManager(QObject *parent) : QObject(parent) {}

void ScreenshotManager::refresh(const QString &versionId)
{
    m_currentVersion = versionId;
    qDeleteAll(m_items);
    m_items.clear();
    m_qml.clear();

    const QString base = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    const QDir d(base + "/versions/" + versionId + "/screenshots");
    if (!d.exists()) {
        // 演示数据
        const QStringList demos = { "2026-07-24_22.13.45.png", "2026-07-24_21.50.12.png",
                                    "2026-07-23_19.05.30.png", "2026-07-22_15.32.08.png" };
        for (const QString &n : demos) {
            auto *s = new ScreenshotItem(this);
            s->setName(n);
            s->setPath(base + "/screenshots/" + n);
            s->setTakenAt(QDateTime::currentDateTime().addDays(-QRandomGenerator::global()->bounded(0, 5)));
            s->setSizeBytes(500 * 1024 + QRandomGenerator::global()->bounded(2 * 1024 * 1024));
            m_items.append(s);
            m_qml.append(s);
        }
        emit screenshotsChanged();
        return;
    }
    const QFileInfoList files = d.entryInfoList({"*.png", "*.jpg"}, QDir::Files);
    for (const QFileInfo &fi : files) {
        auto *s = new ScreenshotItem(this);
        s->setName(fi.fileName());
        s->setPath(fi.absoluteFilePath());
        s->setTakenAt(fi.lastModified());
        s->setSizeBytes(fi.size());
        m_items.append(s);
        m_qml.append(s);
    }
    emit screenshotsChanged();
}

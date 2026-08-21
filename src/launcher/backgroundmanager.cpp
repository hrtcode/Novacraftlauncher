#include "backgroundmanager.h"

#include <QSettings>
#include <QStandardPaths>
#include <QDir>
#include <QFileInfo>
#include <QDebug>

BackgroundManager::BackgroundManager(QObject *parent) : QObject(parent)
{
    QSettings s("NovaCraft", "NovaCraftLauncher");
    m_wallpaperPath = s.value("bg.path").toString();
    m_opacity     = s.value("bg.opacity", 1.0).toDouble();
    m_blur        = s.value("bg.blur", 0).toDouble();
    m_hue         = s.value("bg.hue", 0).toInt();
    m_saturation  = s.value("bg.saturation", 100).toInt();
    m_preset      = s.value("bg.preset", "Aurora").toString();
}

QStringList BackgroundManager::presets() const
{
    return {"Aurora", "Galaxy", "Sunset", "Forest", "Ocean", "Mint", "Crimson", "Mono"};
}

void BackgroundManager::setWallpaperUrl(const QUrl &u)
{
    setWallpaperPath(u.toLocalFile());
}

void BackgroundManager::setWallpaperPath(const QString &p)
{
    if (m_wallpaperPath == p) return;
    m_wallpaperPath = p;
    QSettings s("NovaCraft", "NovaCraftLauncher");
    s.setValue("bg.path", p);
    emit wallpaperChanged();
}

void BackgroundManager::setOpacity(qreal v)
{
    if (qFuzzyCompare(m_opacity, v)) return;
    m_opacity = qBound(0.0, v, 1.0);
    QSettings s("NovaCraft", "NovaCraftLauncher");
    s.setValue("bg.opacity", m_opacity);
    emit opacityChanged();
}

void BackgroundManager::setBlur(qreal v)
{
    if (qFuzzyCompare(m_blur, v)) return;
    m_blur = qBound(0.0, v, 30.0);
    QSettings s("NovaCraft", "NovaCraftLauncher");
    s.setValue("bg.blur", m_blur);
    emit blurChanged();
}

void BackgroundManager::setHueShift(int v)
{
    if (m_hue == v) return;
    m_hue = ((v % 360) + 360) % 360;
    QSettings s("NovaCraft", "NovaCraftLauncher");
    s.setValue("bg.hue", m_hue);
    emit hueShiftChanged();
}

void BackgroundManager::setSaturation(int v)
{
    if (m_saturation == v) return;
    m_saturation = qBound(0, v, 200);
    QSettings s("NovaCraft", "NovaCraftLauncher");
    s.setValue("bg.saturation", m_saturation);
    emit saturationChanged();
}

void BackgroundManager::setPreset(const QString &p)
{
    if (m_preset == p) return;
    m_preset = p;
    QSettings s("NovaCraft", "NovaCraftLauncher");
    s.setValue("bg.preset", p);
    emit presetChanged();
    emit notify(QStringLiteral("已切换主题：%1").arg(p));
}

void BackgroundManager::loadDefault()
{
    if (!m_wallpaperPath.isEmpty() && QFileInfo::exists(m_wallpaperPath)) return;
    // 默认预置 4 张内置背景到用户目录
    const QString dir = QDir(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation))
                          .filePath("wallpapers");
    QDir().mkpath(dir);
    m_wallpaperPath = dir + "/aurora.png";
    emit wallpaperChanged();
}

void BackgroundManager::clear()
{
    m_wallpaperPath.clear();
    QSettings s("NovaCraft", "NovaCraftLauncher");
    s.remove("bg.path");
    emit wallpaperChanged();
}

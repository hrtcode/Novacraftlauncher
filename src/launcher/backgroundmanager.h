#pragma once

#include <QObject>
#include <QString>
#include <QUrl>
#include <QColor>

class BackgroundManager : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QUrl wallpaperUrl READ wallpaperUrl WRITE setWallpaperUrl NOTIFY wallpaperChanged)
    Q_PROPERTY(QString wallpaperPath READ wallpaperPath WRITE setWallpaperPath NOTIFY wallpaperChanged)
    Q_PROPERTY(qreal opacity READ opacity WRITE setOpacity NOTIFY opacityChanged)
    Q_PROPERTY(qreal blur READ blur WRITE setBlur NOTIFY blurChanged)
    Q_PROPERTY(int hueShift READ hueShift WRITE setHueShift NOTIFY hueShiftChanged)
    Q_PROPERTY(int saturation READ saturation WRITE setSaturation NOTIFY saturationChanged)
    Q_PROPERTY(QString preset READ preset WRITE setPreset NOTIFY presetChanged)
    Q_PROPERTY(QStringList presets READ presets CONSTANT)

public:
    explicit BackgroundManager(QObject *parent = nullptr);

    QUrl wallpaperUrl() const { return QUrl::fromLocalFile(m_wallpaperPath); }
    QString wallpaperPath() const { return m_wallpaperPath; }
    qreal opacity() const { return m_opacity; }
    qreal blur() const { return m_blur; }
    int hueShift() const { return m_hue; }
    int saturation() const { return m_saturation; }
    QString preset() const { return m_preset; }
    QStringList presets() const;

    void setWallpaperUrl(const QUrl &u);
    void setWallpaperPath(const QString &p);
    void setOpacity(qreal v);
    void setBlur(qreal v);
    void setHueShift(int v);
    void setSaturation(int v);
    void setPreset(const QString &p);

    Q_INVOKABLE void loadDefault();
    Q_INVOKABLE void clear();

signals:
    void wallpaperChanged();
    void opacityChanged();
    void blurChanged();
    void hueShiftChanged();
    void saturationChanged();
    void presetChanged();
    void notify(const QString &m);

private:
    QString m_wallpaperPath;
    qreal m_opacity = 1.0;
    qreal m_blur = 0;
    int m_hue = 0;
    int m_saturation = 100;
    QString m_preset = "Aurora";
};

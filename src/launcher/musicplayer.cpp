#include "musicplayer.h"

#include <QDir>
#include <QStandardPaths>
#include <QFileInfo>
#include <QUrl>
#include <QMediaMetaData>
#include <QRandomGenerator>
#include <QDebug>

MusicPlayer::MusicPlayer(QObject *parent) : QObject(parent)
{
    m_audio.setVolume(0.5);
    m_player.setAudioOutput(&m_audio);
    connect(&m_player, &QMediaPlayer::playbackStateChanged, this, &MusicPlayer::playingChanged);
    connect(&m_player, &QMediaPlayer::positionChanged, this, &MusicPlayer::positionChanged);
    connect(&m_player, &QMediaPlayer::durationChanged, this, &MusicPlayer::durationChanged);
    connect(&m_player, &QMediaPlayer::mediaStatusChanged, this, [this](QMediaPlayer::MediaStatus s) {
        if (s == QMediaPlayer::EndOfMedia) {
            if (m_loop) play();
            else next();
        }
    });
    connect(&m_player, &QMediaPlayer::errorOccurred, this, [this](QMediaPlayer::Error, const QString &e) {
        emit error(e);
    });
}

MusicPlayer::~MusicPlayer() = default;

QString MusicPlayer::currentTitle() const
{
    if (m_idx < 0 || m_idx >= m_tracks.size()) return {};
    return m_tracks[m_idx]->title();
}

void MusicPlayer::setVolume(int v)
{
    v = qBound(0, v, 100);
    m_audio.setVolume(v / 100.0);
    emit volumeChanged();
}

void MusicPlayer::setCurrentIndex(int i)
{
    if (i == m_idx) return;
    if (i < 0 || i >= m_tracks.size()) return;
    m_idx = i;
    emit currentIndexChanged();
    emit currentTitleChanged();
    m_player.setSource(QUrl::fromLocalFile(m_tracks[i]->path()));
    m_player.play();
}

void MusicPlayer::play()
{
    if (m_tracks.isEmpty()) { loadDefaultPlaylist(); return; }
    if (m_idx < 0) m_idx = 0;
    if (m_player.source().isEmpty())
        m_player.setSource(QUrl::fromLocalFile(m_tracks[m_idx]->path()));
    m_player.play();
    emit currentTitleChanged();
}

void MusicPlayer::pause() { m_player.pause(); }
void MusicPlayer::stop()  { m_player.stop(); }

void MusicPlayer::next()
{
    if (m_tracks.isEmpty()) return;
    if (m_shuffle) {
        m_idx = QRandomGenerator::global()->bounded(m_tracks.size());
    } else {
        m_idx = (m_idx + 1) % m_tracks.size();
    }
    setCurrentIndex(m_idx);
}

void MusicPlayer::previous()
{
    if (m_tracks.isEmpty()) return;
    m_idx = (m_idx - 1 + m_tracks.size()) % m_tracks.size();
    setCurrentIndex(m_idx);
}

void MusicPlayer::seek(qint64 ms)
{
    m_player.setPosition(ms);
}

void MusicPlayer::loadDefaultPlaylist()
{
    qDeleteAll(m_tracks);
    m_tracks.clear();
    m_qml.clear();
    // 内置 4 个免费 BGM 候选（C418 经典，Minecraft 风格）
    // 用户需要自己把音乐文件放在 %APPDATA%/NovaCraft/music/ 下
    const QString dir = QDir(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation))
                          .filePath("music");
    QDir().mkpath(dir);
    QStringList candidates = {
        "Sweden.mp3", "Minecraft.mp3", "Subwoofer Lullaby.mp3", "Living Mice.mp3",
        "Haggstrom.mp3", "Mice on Venus.mp3", "Dry Hands.mp3", "Wet Hands.mp3",
        "Clark.mp3", "Danny.mp3", "Beginning 2.mp3", "Floating Trees.mp3"
    };
    for (const QString &name : candidates) {
        const QString path = QDir(dir).filePath(name);
        if (QFile::exists(path)) {
            auto *t = new MusicTrack;
            t->m_title = QFileInfo(name).baseName();
            t->m_artist = "C418";
            t->m_path = path;
            m_tracks.append(t);
            m_qml.append(t);
        }
    }
    // 如果一个都没有，放一个占位
    if (m_tracks.isEmpty()) {
        emit notify("未找到音乐文件。请将 mp3 放入「设置 → 音乐」指定目录");
    }
    emit tracksChanged();
}

void MusicPlayer::addLocalFile(const QString &path)
{
    if (!QFile::exists(path)) return;
    auto *t = new MusicTrack;
    t->m_title = QFileInfo(path).baseName();
    t->m_path = path;
    m_tracks.append(t);
    m_qml.append(t);
    emit tracksChanged();
}

void MusicPlayer::addLocalFolder(const QString &folder)
{
    QDir d(folder);
    if (!d.exists()) return;
    const QStringList files = d.entryList({"*.mp3", "*.wav", "*.ogg", "*.flac"}, QDir::Files);
    for (const QString &f : files) addLocalFile(d.filePath(f));
}

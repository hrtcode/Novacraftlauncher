#pragma once

#include <QObject>
#include <QString>
#include <QStringList>
#include <QMediaPlayer>
#include <QAudioOutput>
#include <QList>

class MusicTrack : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString title READ title CONSTANT)
    Q_PROPERTY(QString artist READ artist CONSTANT)
    Q_PROPERTY(QString path READ path CONSTANT)
    Q_PROPERTY(int duration READ duration CONSTANT)
public:
    explicit MusicTrack(QObject *parent = nullptr) : QObject(parent) {}
    QString m_title, m_artist, m_path;
    int m_duration = 0;
    QString title() const { return m_title; }
    QString artist() const { return m_artist; }
    QString path() const { return m_path; }
    int duration() const { return m_duration; }
};

class MusicPlayer : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool playing READ playing NOTIFY playingChanged)
    Q_PROPERTY(int volume READ volume WRITE setVolume NOTIFY volumeChanged)
    Q_PROPERTY(qint64 position READ position NOTIFY positionChanged)
    Q_PROPERTY(qint64 duration READ duration NOTIFY durationChanged)
    Q_PROPERTY(QString currentTitle READ currentTitle NOTIFY currentTitleChanged)
    Q_PROPERTY(QList<QObject*> tracks READ tracksAsObjects NOTIFY tracksChanged)
    Q_PROPERTY(int currentIndex READ currentIndex WRITE setCurrentIndex NOTIFY currentIndexChanged)
    Q_PROPERTY(bool shuffle READ shuffle WRITE setShuffle NOTIFY shuffleChanged)
    Q_PROPERTY(bool loop READ loop WRITE setLoop NOTIFY loopChanged)

public:
    explicit MusicPlayer(QObject *parent = nullptr);
    ~MusicPlayer() override;

    bool playing() const { return m_player.playbackState() == QMediaPlayer::PlayingState; }
    int volume() const { return int(m_audio.volume() * 100); }
    qint64 position() const { return m_player.position(); }
    qint64 duration() const { return m_player.duration(); }
    QString currentTitle() const;
    QList<QObject*> tracksAsObjects() const { return m_qml; }
    int currentIndex() const { return m_idx; }
    bool shuffle() const { return m_shuffle; }
    bool loop() const { return m_loop; }

    void setVolume(int v);
    void setCurrentIndex(int i);
    void setShuffle(bool b) { m_shuffle = b; emit shuffleChanged(); }
    void setLoop(bool b)    { m_loop = b; emit loopChanged(); }

    Q_INVOKABLE void play();
    Q_INVOKABLE void pause();
    Q_INVOKABLE void stop();
    Q_INVOKABLE void next();
    Q_INVOKABLE void previous();
    Q_INVOKABLE void seek(qint64 ms);
    Q_INVOKABLE void loadDefaultPlaylist();
    Q_INVOKABLE void addLocalFile(const QString &path);
    Q_INVOKABLE void addLocalFolder(const QString &dir);

signals:
    void playingChanged();
    void volumeChanged();
    void positionChanged();
    void durationChanged();
    void currentTitleChanged();
    void tracksChanged();
    void currentIndexChanged();
    void shuffleChanged();
    void loopChanged();
    void notify(const QString &m);
    void error(const QString &m);

private:
    QMediaPlayer  m_player;
    QAudioOutput  m_audio;
    QList<MusicTrack*> m_tracks;
    QList<QObject*> m_qml;
    int m_idx = -1;
    bool m_shuffle = false;
    bool m_loop = false;
};

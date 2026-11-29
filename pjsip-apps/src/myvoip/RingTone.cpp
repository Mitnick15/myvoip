#include "RingTone.h"

#include <QByteArray>
#include <QDataStream>
#include <QDir>
#include <QFile>
#include <QtMath>

#ifndef WIN32_LEAN_AND_MEAN
#  define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <mmsystem.h>

bool RingTone::s_playing = false;

#ifndef M_PI
#  define M_PI 3.14159265358979323846
#endif

static QByteArray buildRingWav()
{
    const int rate = 44100;
    const int toneMs = 1000;      // 响 1 秒
    const int gapMs  = 1000;      // 停 1 秒
    const int toneN = rate * toneMs / 1000;
    const int gapN  = rate * gapMs / 1000;
    const int total = toneN + gapN;

    QByteArray pcm;
    pcm.resize(total * 2);
    qint16 *s = reinterpret_cast<qint16 *>(pcm.data());

    const int fade = rate / 100;  // 10ms 淡入淡出，避免爆音
    for (int i = 0; i < toneN; ++i) {
        double t = double(i) / rate;
        double env = 1.0;
        if (i < fade)              env = double(i) / fade;
        if (i > toneN - fade)      env = double(toneN - i) / fade;
        // 440Hz + 480Hz 双音（经典回铃音）
        double v = 0.5 * (qSin(2 * M_PI * 440 * t) + qSin(2 * M_PI * 480 * t));
        v *= 0.25 * env;
        s[i] = qint16(v * 32767.0);
    }
    for (int i = 0; i < gapN; ++i)
        s[toneN + i] = 0;

    QByteArray wav;
    QDataStream ds(&wav, QIODevice::WriteOnly);
    ds.setByteOrder(QDataStream::LittleEndian);

    auto put32 = [&ds](quint32 v) { ds << v; };
    auto put16 = [&ds](quint16 v) { ds << v; };

    ds.writeRawData("RIFF", 4);
    put32(quint32(36 + pcm.size()));
    ds.writeRawData("WAVE", 4);

    ds.writeRawData("fmt ", 4);
    put32(16);            // fmt chunk size
    put16(1);             // PCM
    put16(1);             // mono
    put32(rate);
    put32(rate * 2);      // byte rate
    put16(2);             // block align
    put16(16);            // bits per sample

    ds.writeRawData("data", 4);
    put32(quint32(pcm.size()));
    ds.writeRawData(pcm.constData(), pcm.size());

    return wav;
}

QString RingTone::ensureWavFile()
{
    QString path = QDir::tempPath() + "/myvoip_ring.wav";
    QFile f(path);
    if (f.exists() && f.size() > 1000)
        return path;

    if (!f.open(QIODevice::WriteOnly))
        return QString();

    f.write(buildRingWav());
    f.close();
    return path;
}

void RingTone::start()
{
    QString path = ensureWavFile();
    if (path.isEmpty())
        return;

    PlaySoundW(reinterpret_cast<LPCWSTR>(path.utf16()), nullptr,
               SND_FILENAME | SND_ASYNC | SND_LOOP | SND_NODEFAULT);
    s_playing = true;
}

void RingTone::stop()
{
    if (!s_playing)
        return;
    PlaySoundW(nullptr, nullptr, 0);
    s_playing = false;
}

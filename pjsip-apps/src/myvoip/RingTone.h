#pragma once

#include <QString>

/**
 * 来电铃声：第一次使用时在临时目录生成一个 "1 \u79D2\u54CD + 1 \u79D2\u505C" 的双音 WAV，
 * 用 Win32 PlaySound 循环播放。不依赖 Qt Multimedia。
 */
class RingTone
{
public:
    static void start();
    static void stop();
    static bool isPlaying() { return s_playing; }

private:
    static QString ensureWavFile();
    static bool s_playing;
};

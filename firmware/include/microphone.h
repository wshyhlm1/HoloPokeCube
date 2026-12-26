#pragma once
#include <Arduino.h>

class Microphone {
public:
    void begin();
    void update();
    void report() const;
    uint32_t blockCount() const { return blocks; }
    const char* state() const;

    float db = -96.0f;
    float level = 0.0f;       // 平滑响度 0..1
    float beatPulse = 0.0f;   // 鼓点/声音突增瞬时脉冲 0..1（供音乐伴舞）
    bool violet = false;      // 兼容自检光圈切色
    bool blowing = false;     // 当前是否检测到持续吹气

    // 事件消费接口（每次触发返回一次 true，避免漏触发）
    bool takeDoubleClap();
    bool takeLoudShout();

private:
    void analyze(const int32_t* stereo);
    bool ready = false;
    uint32_t blocks = 0, lastData = 0, hit = 0, flash = 0;
    uint32_t wind = 0, beat = 0, shoutCooldown = 0;
    float noise = -75.0f;
    int quiet = 0, gapBlocks = 0, sustained = 0;
    bool armed = true;
    bool pendingDoubleClap = false;
    bool pendingShout = false;
};

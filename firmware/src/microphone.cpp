#include "microphone.h"
#include "pin_config.h"
#include <driver/i2s.h>
#include <driver/gpio.h>
#include <math.h>

namespace {
constexpr i2s_port_t port = I2S_NUM_0;
constexpr size_t samples = 160; // 10 ms at 16 kHz, two 32-bit slots per frame
int32_t pcm[2 * samples];
}

void Microphone::begin() {
    i2s_config_t cfg{};
    cfg.mode = i2s_mode_t(I2S_MODE_MASTER | I2S_MODE_RX);
    cfg.sample_rate = 16000;
    cfg.bits_per_sample = I2S_BITS_PER_SAMPLE_32BIT;
    cfg.bits_per_chan = I2S_BITS_PER_CHAN_32BIT;
    cfg.channel_format = I2S_CHANNEL_FMT_RIGHT_LEFT;
    cfg.communication_format = I2S_COMM_FORMAT_STAND_I2S;
    cfg.dma_buf_count = 20; // Buffer across SPI redraws.
    cfg.dma_buf_len = samples;
    cfg.intr_alloc_flags = ESP_INTR_FLAG_LEVEL1;

    i2s_pin_config_t pins{};
    pins.mck_io_num = I2S_PIN_NO_CHANGE;
    pins.bck_io_num = MIC_SCK;
    pins.ws_io_num = MIC_WS;
    pins.data_in_num = MIC_SD;
    pins.data_out_num = I2S_PIN_NO_CHANGE;

    esp_err_t err = i2s_driver_install(port, &cfg, 0, nullptr);
    if (err == ESP_OK) {
        err = i2s_set_pin(port, &pins);
        if (err != ESP_OK) i2s_driver_uninstall(port);
    }
    if (err != ESP_OK) {
        Serial.printf("I2S init failed: %s\n", esp_err_to_name(err));
        return;
    }
    gpio_set_pull_mode(gpio_num_t(MIC_SD), GPIO_PULLDOWN_ONLY);
    ready = true;
}

void Microphone::update() {
    if (!ready) return;
    size_t bytes;
    for (int i = 0; i < 20; ++i) {
        if (i2s_read(port, pcm, sizeof pcm, &bytes, 0) != ESP_OK || bytes != sizeof pcm) break;
        lastData = millis();
        analyze(pcm);
    }
    beatPulse *= 0.86f;
    if (beatPulse < 0.01f) beatPulse = 0.0f;
}

bool Microphone::takeDoubleClap() {
    if (!pendingDoubleClap) return false;
    pendingDoubleClap = false;
    return true;
}

bool Microphone::takeLoudShout() {
    if (!pendingShout) return false;
    pendingShout = false;
    return true;
}

void Microphone::analyze(const int32_t* stereo) {
    // L/R grounded: process the left slot. Remove DC before calculating RMS.
    // Accumulate signed 24-bit samples before normalization. Even the largest
    // possible stereo-slot delta squared times 160 fits comfortably in int64.
    int64_t sum=0, power=0, differences=0;
    int32_t prev=0;
    for (size_t i = 0; i < samples; ++i) {
        int32_t v=stereo[i*2]>>8;
        sum += v;
        power += int64_t(v)*v;
        if(i)differences+=int64_t(v-prev)*(v-prev);
        prev = v;
    }
    ++blocks;
    constexpr float scale=1.f/(8388608.f*8388608.f);
    float ac=float(power-sum*sum/int64_t(samples))*scale;
    float delta=float(differences)*scale;
    db = 10.f * log10f(fmaxf(2.51e-10f, ac / samples));
    if (db < -95.f) ++quiet; else quiet = 0;
    level = fmaxf(level * 0.92f, constrain((db + 78.f) / 52.f, 0.f, 1.f));

    if (blocks < 20 || quiet > 30) {
        sustained = gapBlocks = 0;
        hit = 0;
        armed = true;
        blowing = false;
        return;
    }
    if (blocks < 150) {
        noise += (db - noise) * 0.05f;
        return;
    }

    float rise = db - noise;
    noise += (db - noise) * (rise < 0 ? 0.045f : 0.004f);

    // 音乐节拍 / 突增音量脉冲
    if (rise > 8.5f && db > -58.f && blocks - beat > 14) {
        beat = blocks;
        beatPulse = constrain((rise - 6.f) / 18.f, 0.35f, 1.0f);
    }

    // 大声喊叫 / 剧烈声响（吓唬可达鸭、惊醒宝可梦）
    if (rise > 20.f && db > -34.f && blocks > shoutCooldown) {
        shoutCooldown = blocks + 90;
        pendingShout = true;
    }

    // 持续低频气流 -> 吹气检测
    if (rise > 9.f && db > -47.f && delta < ac * 0.29f) sustained = min(36, sustained + 1);
    else sustained = max(0, sustained - 3);
    if (sustained >= 26) wind = blocks;
    blowing = (wind > 0 && blocks - wind < 45);

    // 清脆双拍手检测（两次间隔 180~750ms 的明亮瞬态）
    if (rise < 7.f || db < -60.f) {
        if (++gapBlocks > 5) armed = true;
    } else {
        gapBlocks = 0;
        if (armed && rise > 13.5f && db > -46.f && delta > ac * 0.17f) {
            armed = false;
            if (hit && blocks - hit >= 18 && blocks - hit <= 75) {
                violet = !violet;
                flash = blocks;
                hit = 0;
                pendingDoubleClap = true;
            } else if (!hit || blocks - hit > 75) {
                hit = blocks;
            }
        }
    }
}

const char* Microphone::state() const {
    if (!ready) return "I2S ERR";
    if (millis() - lastData > 600) return "NO DMA";
    if (quiet > 30) return "NO DATA";
    if (blocks < 150) return "CAL";
    if (flash && blocks - flash < 95) return "CLAP x2";
    if (blowing) return "WIND?";
    if (beat && blocks - beat < 18) return "PULSE";
    return "LEVEL";
}

void Microphone::report() const {
    Serial.printf("MIC %s %.1f dBFS, floor %.1f dBFS\n", state(), db, noise);
}

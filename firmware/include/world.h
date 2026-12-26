#pragma once
#include <stdint.h>
#ifdef __wasm__
#define WASM_IMP(name) __attribute__((import_module("env"), import_name(#name)))
extern "C" {
WASM_IMP(sinf)  float sinf(float);
WASM_IMP(cosf)  float cosf(float);
WASM_IMP(roundf) float roundf(float);
WASM_IMP(sqrtf) float sqrtf(float);
WASM_IMP(fmodf) float fmodf(float, float);
WASM_IMP(fabsf) float fabsf(float);
}
#else
#include <math.h>
#endif

// ============================================================================
// 全息宝可梦 120x120 像素艺术互动世界 (每逻辑像素 = 2x2 物理像素 -> 240x240 RGB565)
// 同一份 C++ 渲染代码同时运行于 ESP32-C3 实机与桌面离线预览工具，所见即所得！
//
// 7 大主角：
//   0: 皮卡丘 (星空电光草地 / 番茄酱撞玻璃 / 十万伏特)
//   1: 呆呆兽 (粉霞钓鱼池 / 2.5s延迟问号 / 大舌贝咬尾巴)
//   2: 百变怪 (霓虹果冻变身秀 / 8种豆豆眼形态含豆豆眼精灵球)
//   3: 拉普拉斯 (极光物理倾斜海面 / 吹气雪花 / 绝对零度结冰)
//   4: 可达鸭 (荷塘超能力实验室 / 头痛蓄力 / 失重精神强念)
//   5: 恶作剧耿鬼 (幽灵暗影剧场 / 隐身红眼白牙 / 捉迷藏 / 影子球)
//   6: 伊布 (星愿花海进化祭坛 / 5大元素进化石限时变身)
// ============================================================================

struct PokeInput {
    float t             = 0.0f;  // 场景累计秒数
    float tilt          = 0.0f;  // 左右倾斜 (-1..+1)
    float lift          = 0.0f;  // 前后俯仰 (-1..+1)
    float sound         = 0.0f;  // 声音响度 (0..1)
    float beat          = 0.0f;  // 音乐鼓点脉冲 (0..1)
    float gust          = 0.0f;  // 吹气强度 (0..1)
    float waterTilt     = 0.0f;  // 拉普拉斯弹簧阻尼海面倾角 (-1..+1)
    float skill         = 0.0f;  // 技能/变身/进化/结冰剩余强度 (0..1)
    float feed          = 0.0f;  // 轻敲/投喂开心动画 (0..1)
    float bonk          = 0.0f;  // 皮卡丘撞玻璃贴脸 (0..1)
    float slowAlert     = 0.0f;  // 呆呆兽 2.5s 反射弧问号 (0..1)
    float shellder      = 0.0f;  // 呆呆兽尾巴被大舌贝咬住 (0 或 1)
    float headache      = 0.0f;  // 可达鸭头痛蓄力值 (0..1)
    float gengarHide    = 0.0f;  // 耿鬼钻影子捉迷藏 (0..1)
    float transition    = 0.0f;  // 切精灵精灵球转场 (0..1)
    int   subForm       = 0;     // 百变怪形态(0..7) 或 伊布进化形态(0..5)
    bool  dittoDisguise = false; // 20% 概率百变怪顶包伪装
    bool  sleeping      = false; // 25 分钟无动静自动犯困 / 晚安微光模式
};

struct World {
    uint16_t* out;
    PokeInput in;

    typedef uint32_t Ink;
    static constexpr Ink inkBlack  = 0x050611;
    static constexpr Ink inkNight  = 0x090b22;
    static constexpr Ink inkMilk   = 0xfff6dc;
    static constexpr Ink inkGold   = 0xffd24d;
    static constexpr Ink inkPink   = 0xff7da8;

    static inline int lo(int a, int b) { return a < b ? a : b; }
    static inline int hi(int a, int b) { return a > b ? a : b; }
    static inline int clampi(int v, int a, int b) { return v < a ? a : (v > b ? b : v); }
    static inline int wave(float phase, float amp) { return int(roundf(sinf(phase) * amp)); }

    static inline Ink mix(Ink a, Ink b, int p) {
        p = clampi(p, 0, 256);
        int q = 256 - p;
        return ((((a & 0xff00ff) * q + (b & 0xff00ff) * p) >> 8) & 0xff00ff)
             | ((((a & 0x00ff00) * q + (b & 0x00ff00) * p) >> 8) & 0x00ff00);
    }

    inline Ink dimIfSleep(Ink c) const {
        return in.sleeping ? mix(c, 0x02030a, 155) : c;
    }

    // 核心像素块绘制（2x2 物理像素，大端 RGB565）
    void box(int x, int y, int w, int h, Ink c) {
        if (w <= 0 || h <= 0) return;
        int l = hi(0, x), r = lo(120, x + w), top = hi(0, y), end = lo(120, y + h);
        if (l >= r || top >= end) return;
        c = dimIfSleep(c);
        uint16_t rgb = ((c >> 8) & 0xf800) | ((c >> 5) & 0x07e0) | ((c >> 3) & 31);
        uint16_t v = (rgb >> 8) | (rgb << 8);
        for (int j = top; j < end; ++j) {
            uint16_t* p = out + 480 * j + 2 * l;
            for (int i = l; i < r; ++i, p += 2) p[0] = p[1] = p[240] = p[241] = v;
        }
    }

    void dot(int x, int y, Ink c) { box(x, y, 1, 1, c); }

    void oval(int x, int y, int rx, int ry, Ink c) {
        if (rx < 0 || ry < 0) return;
        if (ry == 0) { box(x - rx, y, rx * 2 + 1, 1, c); return; }
        int dx = rx;
        for (int i = 0; i <= ry; ++i) {
            while (dx > 0 && dx * dx * ry * ry > rx * rx * (ry * ry - i * i)) --dx;
            box(x - dx, y + i, 2 * dx + 1, 1, c);
            if (i) box(x - dx, y - i, 2 * dx + 1, 1, c);
        }
    }

    void ring(int x, int y, int r, Ink c) {
        for (int a = 0; a < 48; ++a) {
            float rad = a * 0.1309f;
            dot(x + int(roundf(cosf(rad) * r)), y + int(roundf(sinf(rad) * r)), c);
        }
    }

    void line(int x0, int y0, int x1, int y1, Ink c, int thick = 1) {
        int dx = x1 - x0, dy = y1 - y0;
        int steps = hi(dx < 0 ? -dx : dx, dy < 0 ? -dy : dy);
        if (steps == 0) { box(x0, y0, thick, thick, c); return; }
        for (int i = 0; i <= steps; ++i) {
            int xx = x0 + dx * i / steps;
            int yy = y0 + dy * i / steps;
            box(xx, yy, thick, thick, c);
        }
    }

    void tri(int x0, int y0, int x1, int y1, int x2, int y2, Ink c) {
        // 轻量扫描线三角形填充（用于精致尖耳、闪电尾巴、恶魔角）
        if (y0 > y1) { int t = y0; y0 = y1; y1 = t; t = x0; x0 = x1; x1 = t; }
        if (y0 > y2) { int t = y0; y0 = y2; y2 = t; t = x0; x0 = x2; x2 = t; }
        if (y1 > y2) { int t = y1; y1 = y2; y2 = t; t = x1; x1 = x2; x2 = t; }
        int totalH = y2 - y0;
        if (totalH == 0) return;
        for (int y = y0; y <= y2; ++y) {
            bool second = (y > y1) || (y1 == y0);
            int segH = second ? (y2 - y1) : (y1 - y0);
            if (segH == 0) segH = 1;
            int ax = x0 + (x2 - x0) * (y - y0) / totalH;
            int bx = second ? (x1 + (x2 - x1) * (y - y1) / segH)
                            : (x0 + (x1 - x0) * (y - y0) / segH);
            if (ax > bx) { int t = ax; ax = bx; bx = t; }
            box(ax, y, bx - ax + 1, 1, c);
        }
    }

    void star(int x, int y, int r, Ink c) {
        if (r <= 0) { dot(x, y, c); return; }
        box(x - r, y, r * 2 + 1, 1, c);
        box(x, y - r, 1, r * 2 + 1, c);
        if (r > 2) box(x - 1, y - 1, 3, 3, c);
        dot(x, y, 0xffffff);
    }

    void heart(int x, int y, Ink c) {
        box(x - 2, y - 1, 2, 2, c); box(x + 1, y - 1, 2, 2, c);
        box(x - 2, y, 5, 2, c);     box(x - 1, y + 2, 3, 1, c);
        dot(x, y + 3, c);           dot(x - 1, y - 1, 0xffffff);
    }

    void musicNote(int x, int y, Ink c) {
        oval(x, y, 2, 1, c);
        box(x + 2, y - 6, 1, 7, c);
        box(x + 2, y - 6, 4, 2, c);
    }

    void snowflake(int x, int y, int r, Ink c) {
        box(x - r, y, r * 2 + 1, 1, c);
        box(x, y - r, 1, r * 2 + 1, c);
        if (r >= 2) {
            dot(x - 1, y - 1, c); dot(x + 1, y + 1, c);
            dot(x - 1, y + 1, c); dot(x + 1, y - 1, c);
        }
        dot(x, y, 0xffffff);
    }

    void sweatDrop(int x, int y) {
        oval(x, y + 2, 2, 2, 0x55d8ff);
        box(x - 1, y, 3, 2, 0x55d8ff);
        dot(x, y - 1, 0x9cf2ff);
        dot(x - 1, y + 1, 0xffffff);
    }

    void angerMark(int x, int y) {
        Ink r = 0xff3b5c;
        box(x - 3, y - 2, 2, 1, r); box(x - 2, y - 3, 1, 2, r);
        box(x + 2, y - 2, 2, 1, r); box(x + 2, y - 3, 1, 2, r);
        box(x - 3, y + 2, 2, 1, r); box(x - 2, y + 2, 1, 2, r);
        box(x + 2, y + 2, 2, 1, r); box(x + 2, y + 2, 1, 2, r);
    }

    void questionMark(int x, int y, Ink c) {
        // 像素大问号（呆呆兽 2.5 秒反射弧专属！）
        box(x - 3, y - 7, 7, 2, inkBlack); box(x - 2, y - 6, 5, 2, c);
        box(x + 2, y - 5, 3, 4, inkBlack); box(x + 2, y - 4, 2, 3, c);
        box(x - 1, y - 2, 4, 3, inkBlack); box(x, y - 1, 2, 2, c);
        box(x - 1, y + 1, 3, 2, inkBlack); box(x, y + 1, 2, 1, c);
        box(x - 1, y + 4, 3, 3, inkBlack); box(x, y + 5, 2, 2, c);
    }

    void ketchupBottle(int x, int y) {
        // 皮卡丘最爱的番茄酱瓶！
        box(x - 4, y - 6, 9, 12, inkBlack);
        box(x - 3, y - 5, 7, 10, 0xe82c38);
        box(x - 3, y - 2, 7, 4, inkMilk);   // 白色标签
        box(x - 2, y - 1, 5, 2, 0xff5a5f);  // 标签番茄图标
        box(x - 2, y - 8, 5, 3, 0xffffff);  // 白色瓶盖
        dot(x - 2, y - 4, 0xff9ea2);        // 高光
    }

    void pokeballSprite(int x, int y, int r, bool dittoEyes, float spin) {
        oval(x, y, r + 1, r + 1, inkBlack);
        // 上红下白
        for (int dy = -r; dy <= r; ++dy) {
            int dx = int(sqrtf(float(r * r - dy * dy)));
            Ink col = (dy < 0) ? 0xee3b45 : 0xf4f6fa;
            if (dy < -r / 2) col = 0xff626b;
            if (dy > r / 2)  col = 0xcad3e3;
            box(x - dx, y + dy, dx * 2 + 1, 1, col);
        }
        int midY = y + wave(spin, 1.5f);
        box(x - r, midY - 1, r * 2 + 1, 3, inkBlack);
        oval(x, midY, hi(2, r / 3), hi(2, r / 3), inkBlack);
        oval(x, midY, hi(1, r / 3 - 1), hi(1, r / 3 - 1), 0xffffff);
        oval(x - r / 2, y - r / 2, hi(1, r / 5), 1, 0xffb3b8);
        if (dittoEyes) {
            int ox = wave(spin, 2.0f);
            box(x - 4 + ox, y - r / 2 + 1, 2, 2, inkBlack);
            box(x + 3 + ox, y - r / 2 + 1, 2, 2, inkBlack);
            box(x - 3 + ox, y - r / 2 + 4, 7, 1, inkBlack);
        }
    }

    void drawSky(Ink top, Ink bottom, int horizon, int starCount = 34) {
        for (int y = 0; y < horizon; ++y)
            box(0, y, 120, 1, mix(top, bottom, 256 * y / hi(1, horizon)));
        box(0, horizon, 120, 120 - horizon, inkBlack);
        for (int i = 0; i < starCount; ++i) {
            int x = ((i * 47 + 13) % 120 + int(in.tilt * 3) + 120) % 120;
            int y = (i * i * 7 + i * 11 + 5) % hi(6, horizon - 5) + 2;
            int r = (wave(in.t * 2.2f + i * 1.9f, 7) > 5) ? (i % 2 + 1) : 0;
            star(x, y, r, (i % 3) ? 0x8ea2e8 : inkMilk);
        }
    }

    void drawSleepZzz(int x, int y) {
        if (!in.sleeping) return;
        for (int i = 0; i < 3; ++i) {
            float p = fmodf(in.t * 0.55f + i * 0.33f, 1.0f);
            int zx = x + int(p * 14) + wave(in.t * 2 + i, 2);
            int zy = y - int(p * 26);
            Ink c = (i == 0) ? 0x8fd3ff : 0x5d9ce8;
            int s = (i == 2) ? 3 : 4;
            box(zx, zy, s + 1, 1, c);
            line(zx + s, zy, zx, zy + s, c, 1);
            box(zx, zy + s, s + 1, 1, c);
        }
    }

    void drawFeedHearts(int cx, int cy) {
        if (in.feed <= 0.02f) return;
        for (int i = 0; i < 4; ++i) {
            float p = 1.0f - in.feed;
            int hx = cx + (i - 1) * 12 - 6 + wave(in.t * 6 + i, 3);
            int hy = cy - 26 - int(p * 24) - (i % 2) * 6;
            heart(hx, hy, (i % 2) ? 0xff5c93 : 0xff9ec4);
        }
    }

    // 统一灵动眼/豆豆眼/睡觉眼渲染
    void drawDittoFace(int x, int y, int sp, bool meltGlitch = false) {
        int gx = meltGlitch ? wave(in.t * 40.f, 1.5f) : 0;
        box(x - sp + gx, y, 2, 2, inkBlack);
        box(x + sp - 1 + gx, y, 2, 2, inkBlack);
        box(x - sp + 1, y + 4 + (meltGlitch ? 1 : 0), sp * 2 - 1, 1, inkBlack);
        dot(x - sp, y + 3, inkBlack);
        dot(x + sp, y + 3, inkBlack);
    }

    // ========================================================================
    // 角色立绘 0：皮卡丘（支持豆豆眼伪装 / 撞玻璃 / 唱歌 / 吹气 / 十万伏特）
    // ========================================================================
    void charPikachu(int x, int y, bool dittoEyes) {
        Ink body  = 0xffd52e, hiY = 0xfff078, shY = 0xe3a812, brown = 0x7a4218, red = 0xf2413d;
        bool blink = fmodf(in.t, 4.3f) > 4.08f;
        bool melt = dittoEyes && fmodf(in.t, 5.2f) > 4.95f;
        int earWind = int(in.gust * 9.0f);
        int earBounce = wave(in.t * 5.0f, 2.0f) + int(in.beat * 4.0f);

        // 锯齿闪电尾巴（右侧伸出）
        tri(x + 14, y + 10, x + 28, y - 4, x + 22, y + 10, inkBlack);
        tri(x + 15, y + 9,  x + 26, y - 2, x + 21, y + 8,  brown);
        tri(x + 20, y + 2,  x + 36, y - 16 - earBounce, x + 27, y + 4, inkBlack);
        tri(x + 21, y + 1,  x + 34, y - 14 - earBounce, x + 26, y + 2, body);
        tri(x + 26, y - 6,  x + 33, y - 13 - earBounce, x + 28, y - 3, hiY);

        // 左右长耳朵 + 标志黑耳尖
        int lx = x - 20 + earWind, ly = y - 28 + earBounce;
        int rx = x + 20 + earWind, ry = y - 28 - earBounce;
        tri(x - 12, y - 10, lx - 1, ly - 1, x - 3, y - 14, inkBlack);
        tri(x - 11, y - 10, lx,     ly,     x - 4, y - 13, body);
        tri(x - 16 + earWind / 2, y - 19 + earBounce / 2, lx, ly, x - 11 + earWind / 2, y - 21 + earBounce / 2, inkBlack);

        tri(x + 12, y - 10, rx + 1, ry - 1, x + 3, y - 14, inkBlack);
        tri(x + 11, y - 10, rx,     ry,     x + 4, y - 13, body);
        tri(x + 16 + earWind / 2, y - 19 - earBounce / 2, rx, ry, x + 11 + earWind / 2, y - 21 - earBounce / 2, inkBlack);

        // 胖圆身体与脑袋（撞玻璃时微微横向压扁！）
        int bw = (in.bonk > 0.1f) ? 18 : 16;
        oval(x, y + 9, bw + 1, 14, inkBlack);
        oval(x, y + 9, bw,     13, body);
        oval(x, y + 12, bw - 3, 9, shY);
        oval(x, y + 8, bw - 4, 9, body);

        oval(x, y - 4, bw + 1, 13, inkBlack);
        oval(x, y - 4, bw,     12, body);
        oval(x - 3, y - 9, bw - 6, 5, hiY);

        // 小短手脚（随音乐上下打拍子！）
        int pawLift = int(in.sound * 5.0f + in.beat * 4.0f);
        oval(x - 9, y + 21, 4, 2, shY);
        oval(x + 9, y + 21, 4, 2, shY);
        oval(x - 11, y + 7 - pawLift, 4, 3, hiY);
        oval(x + 11, y + 7 - pawLift, 4, 3, hiY);

        // 标志红脸颊电囊（大招或音乐高潮发亮）
        Ink ck = (in.skill > 0.1f || in.beat > 0.5f) ? 0xff6258 : red;
        oval(x - 11, y + 1, 4, 3, ck);
        oval(x + 11, y + 1, 4, 3, ck);
        dot(x - 12, y, 0xffa8a8);
        dot(x + 10, y, 0xffa8a8);

        // 表情分支
        if (in.sleeping) {
            box(x - 9, y - 4, 5, 1, inkBlack);
            box(x + 5, y - 4, 5, 1, inkBlack);
            box(x - 1, y, 3, 1, inkBlack);
        } else if (dittoEyes) {
            drawDittoFace(x, y - 5, 6, melt);
        } else if (in.bonk > 0.1f) {
            // 撞玻璃 > < 晕乎乎表情！
            line(x - 9, y - 6, x - 5, y - 4, inkBlack); line(x - 5, y - 4, x - 9, y - 2, inkBlack);
            line(x + 9, y - 6, x + 5, y - 4, inkBlack); line(x + 5, y - 4, x + 9, y - 2, inkBlack);
            oval(x, y + 1, 3, 2, 0xd84c5c);
        } else {
            for (int s = -1; s <= 1; s += 2) {
                int ex = x + s * 7;
                if (blink) box(ex - 2, y - 4, 5, 1, inkBlack);
                else {
                    oval(ex, y - 4, 3, 3, inkBlack);
                    dot(ex - 1, y - 5, 0xffffff);
                }
            }
            dot(x, y - 2, inkBlack); // 小鼻子
            if (in.sound > 0.45f || in.skill > 0.1f) {
                oval(x, y + 2, 3, 3, inkBlack);
                box(x - 2, y + 2, 5, 2, 0xf26b7a);
            } else {
                dot(x - 3, y, inkBlack); dot(x - 2, y + 1, inkBlack);
                dot(x - 1, y + 1, inkBlack); dot(x, y, inkBlack);
                dot(x + 1, y + 1, inkBlack); dot(x + 2, y + 1, inkBlack);
                dot(x + 3, y, inkBlack);
            }
        }
    }

    // ========================================================================
    // 角色立绘 1：呆呆兽（2.5s延迟问号 + 大舌贝咬尾巴 + 粉糯趴姿）
    // ========================================================================
    void charSlowpoke(int x, int y, bool dittoEyes) {
        Ink pink = 0xf48fb1, hiP = 0xffbdd4, shP = 0xd1658c, cream = 0xfff0e0;
        bool melt = dittoEyes && fmodf(in.t, 5.2f) > 4.95f;
        int tailWave = wave(in.t * 2.2f, 2.5f);

        // 长粉色尾巴 + 奶油白尾尖（泡在水塘钓鱼！）
        line(x + 14, y + 8, x + 31, y + 4 + tailWave, inkBlack, 5);
        line(x + 14, y + 8, x + 30, y + 4 + tailWave, pink, 3);
        oval(x + 32, y + 3 + tailWave, 4, 3, inkBlack);
        oval(x + 32, y + 3 + tailWave, 3, 2, cream);

        // 彩蛋：紫色大舌贝咔嚓咬住尾巴！
        if (in.shellder > 0.5f) {
            int sx = x + 35, sy = y + 3 + tailWave + wave(in.t * 14.f, 1.5f);
            oval(sx, sy, 8, 7, inkBlack);
            oval(sx, sy, 7, 6, 0x8a5ec2);
            oval(sx + 1, sy - 2, 5, 3, 0xb288e8);
            tri(sx + 5, sy - 4, sx + 10, sy - 7, sx + 7, sy, 0x7349ab);
            box(sx - 4, sy - 2, 5, 4, inkBlack);
            dot(sx - 3, sy - 1, 0xffffff); dot(sx - 1, sy - 1, 0xffffff);
            box(sx - 4, sy + 2, 3, 2, 0xff7096); // 吐小舌头
            sweatDrop(x - 16, y - 18);
        }

        // 胖乎乎趴地身躯 + 4只小白爪
        oval(x + 4, y + 6, 20, 13, inkBlack);
        oval(x + 4, y + 6, 19, 12, pink);
        oval(x + 6, y + 10, 16, 7, shP);
        oval(x + 3, y + 3, 14, 7, hiP);
        oval(x - 10, y + 16, 5, 3, cream);
        oval(x + 14, y + 16, 5, 3, cream);

        // 圆圆大头 + 两只呆萌卷耳
        oval(x - 10, y - 2, 16, 13, inkBlack);
        oval(x - 10, y - 2, 15, 12, pink);
        oval(x - 12, y - 7, 10, 5, hiP);
        // 左右小卷耳
        oval(x - 21, y - 11, 5, 4, inkBlack); oval(x - 21, y - 11, 4, 3, pink); oval(x - 21, y - 11, 2, 1, shP);
        oval(x - 1,  y - 12, 5, 4, inkBlack); oval(x - 1,  y - 12, 4, 3, pink); oval(x - 1,  y - 12, 2, 1, shP);

        // 标志性奶白宽大呆呆嘴
        oval(x - 11, y + 4, 13, 6, inkBlack);
        oval(x - 11, y + 4, 12, 5, cream);
        if (in.sound > 0.45f || in.slowAlert > 0.1f) {
            oval(x - 11, y + 5, 5, 3, 0xd85c7e);
        } else {
            box(x - 16, y + 4, 10, 1, 0xc79b8b);
        }

        // 发呆大眼睛（超慢眨眼）
        if (in.sleeping) {
            box(x - 19, y - 4, 5, 1, inkBlack);
            box(x - 7,  y - 4, 5, 1, inkBlack);
        } else if (dittoEyes) {
            drawDittoFace(x - 11, y - 5, 6, melt);
        } else {
            bool slowBlink = fmodf(in.t, 7.5f) > 7.2f;
            for (int s = -1; s <= 1; s += 2) {
                int ex = x - 11 + s * 6;
                if (slowBlink) box(ex - 2, y - 4, 5, 1, inkBlack);
                else {
                    oval(ex, y - 4, 4, 4, inkBlack);
                    oval(ex, y - 4, 3, 3, 0xffffff);
                    dot(ex + (s < 0 ? 1 : -1), y - 4, inkBlack); // 略微斗鸡发呆眼，超萌！
                }
            }
        }

        if (in.slowAlert > 0.05f) {
            questionMark(x - 12, y - 24 - wave(in.t * 8.f, 2.f), inkGold);
        }
    }

    // ========================================================================
    // 角色立绘 2：百变怪本体（软绵绵果冻物理流动 + 音乐 Q 弹）
    // ========================================================================
    void charDittoBlob(int x, int y) {
        Ink body = 0xd683eb, hiC = 0xf2b5ff, shC = 0xa34fbd;
        float sq = sinf(in.t * 5.2f) * 2.5f + in.sound * 5.0f + in.beat * 5.0f;
        int rx = 22 + int(sq) + int(in.gust * 6.0f);
        int ry = hi(11, 16 - int(sq * 0.6f));
        int flow = int(in.tilt * 7.0f + in.gust * 7.0f);

        // 软软果冻轮廓（多层圆叠加）
        oval(x + flow, y + 5, rx + 1, ry + 1, inkBlack);
        oval(x - 14 + flow / 2, y - 6, 9, 8, inkBlack);
        oval(x + 13 + flow / 2, y - 5, 8, 7, inkBlack);
        oval(x + flow / 2,      y - 10, 11, 8, inkBlack);

        oval(x + flow, y + 5, rx, ry, body);
        oval(x - 14 + flow / 2, y - 6, 8, 7, body);
        oval(x + 13 + flow / 2, y - 5, 7, 6, body);
        oval(x + flow / 2,      y - 10, 10, 7, body);
        // 阴影与布丁高光
        oval(x + flow, y + 10, rx - 3, ry / 2, shC);
        oval(x + flow, y + 4, rx - 4, ry - 4, body);
        oval(x - 5 + flow / 2, y - 10, 6, 3, hiC);
        oval(x - 14 + flow / 2, y - 7, 3, 2, hiC);

        // 标志灵魂豆豆眼 + 大宽微笑
        int fx = x + flow / 2;
        if (in.sleeping) {
            box(fx - 8, y - 2, 4, 1, inkBlack);
            box(fx + 5, y - 2, 4, 1, inkBlack);
            box(fx - 3, y + 3, 7, 1, inkBlack);
        } else {
            box(fx - 7, y - 3, 2, 2, inkBlack);
            box(fx + 6, y - 3, 2, 2, inkBlack);
            oval(fx - 11, y + 1, 2, 1, 0xf272b6);
            oval(fx + 11, y + 1, 2, 1, 0xf272b6);
            if (in.sound > 0.5f) {
                oval(fx, y + 4, 5, 3, inkBlack);
                oval(fx, y + 5, 3, 1, 0xf26b9a);
            } else {
                box(fx - 7, y + 3, 15, 1, inkBlack);
                dot(fx - 8, y + 2, inkBlack);
                dot(fx + 8, y + 2, inkBlack);
            }
        }
    }

    // ========================================================================
    // 角色立绘 3：拉普拉斯（乘龙 — 优雅天蓝 + 立体龟壳钉 + 螺旋卷耳）
    // ========================================================================
    void charLapras(int x, int y, bool dittoEyes) {
        bool frozen = (in.skill > 0.05f);
        Ink blue  = frozen ? 0x8be4ff : 0x4baef2;
        Ink hiB   = frozen ? 0xd9f8ff : 0x8cd7ff;
        Ink shB   = 0x2a76ba;
        Ink cream = 0xfff3cf;
        Ink shell = 0x8998ad, hiS = 0xb5c3d6, shS = 0x5c6a7d;
        bool melt = dittoEyes && fmodf(in.t, 5.2f) > 4.95f;
        int bob = frozen ? 0 : wave(in.t * 2.8f, 2.0f);
        y += bob;

        // 优雅龟壳（右侧）+ 5 颗凸起圆壳钉
        oval(x + 9, y + 7, 19, 14, inkBlack);
        oval(x + 9, y + 7, 18, 13, shell);
        oval(x + 11, y + 11, 15, 7, shS);
        oval(x + 7, y + 2, 11, 6, hiS);
        oval(x + 4,  y - 3, 3, 2, hiS);
        oval(x + 14, y - 1, 3, 2, hiS);
        oval(x + 21, y + 6, 3, 2, hiS);
        oval(x + 12, y + 6, 3, 2, hiS);

        // 水中身体 & 蓝色鳍脚
        oval(x + 2, y + 16, 22, 7, inkBlack);
        oval(x + 2, y + 16, 21, 6, blue);
        oval(x - 10, y + 19, 8, 3, shB);
        oval(x + 15, y + 19, 8, 3, shB);

        // 优雅长脖子 + 奶油肚皮
        box(x - 17, y - 14, 13, 30, inkBlack);
        box(x - 16, y - 13, 11, 28, blue);
        box(x - 16, y - 8, 6, 22, cream);

        // 头部 + 额头小独角 + 标志卷耳
        oval(x - 13, y - 17, 11, 9, inkBlack);
        oval(x - 13, y - 17, 10, 8, blue);
        oval(x - 15, y - 21, 6, 3, hiB);
        tri(x - 16, y - 23, x - 18, y - 29, x - 12, y - 24, cream); // 小独角
        oval(x - 4, y - 20, 5, 5, inkBlack);
        oval(x - 4, y - 20, 4, 4, blue);
        oval(x - 4, y - 20, 2, 2, shB); // 卷耳纹

        // 温柔眉眼与微笑
        if (in.sleeping) {
            box(x - 19, y - 17, 4, 1, inkBlack);
        } else if (dittoEyes) {
            box(x - 18, y - 18, 2, 2, inkBlack);
            box(x - 12, y - 18, 2, 2, inkBlack);
            box(x - 18, y - 14 + (melt ? 1 : 0), 7, 1, inkBlack);
        } else {
            oval(x - 17, y - 18, 3, 3, inkBlack);
            dot(x - 18, y - 19, 0xffffff);
            oval(x - 14, y - 14, 2, 1, inkPink);
            if (in.sound > 0.45f) oval(x - 19, y - 13, 3, 2, 0xe86c82);
            else box(x - 21, y - 13, 4, 1, inkBlack);
        }
    }

    // ========================================================================
    // 角色立绘 4：可达鸭（三根黑呆毛 + 抱头胖掌 + 大扁嘴 + 爆发蓝眼超能力！）
    // ========================================================================
    void charPsyduck(int x, int y, bool dittoEyes) {
        Ink gold = 0xffcf3b, hiG = 0xfff08a, shG = 0xd99b16, beak = 0xfceec7, shBk = 0xd8c38c;
        bool psychic = (in.skill > 0.05f);
        bool melt = dittoEyes && fmodf(in.t, 5.2f) > 4.95f;
        int sh = (psychic || in.headache > 0.35f) ? wave(in.t * 32.f, 1.5f) : 0;
        x += sh;

        // 呆毛 3 根（吹气时乱飘！）
        int wdx = int(in.gust * 6.0f);
        line(x, y - 20, x - 5 + wdx, y - 29, inkBlack, 2);
        line(x, y - 20, x + wdx,     y - 31, inkBlack, 2);
        line(x, y - 20, x + 5 + wdx, y - 29, inkBlack, 2);

        // 圆滚滚胖身 + 鸭脚掌
        oval(x - 9, y + 23, 6, 3, beak);
        oval(x + 9, y + 23, 6, 3, beak);
        oval(x, y + 11, 17, 14, inkBlack);
        oval(x, y + 11, 16, 13, gold);
        oval(x, y + 15, 13, 7, shG);
        oval(x - 3, y + 7, 10, 6, hiG);

        // 圆脑袋
        oval(x, y - 8, 15, 13, inkBlack);
        oval(x, y - 8, 14, 12, gold);
        oval(x - 3, y - 14, 9, 5, hiG);

        // 标志动作：双手紧紧抱着脑袋！
        int handLift = wave(in.t * (psychic ? 24.f : 4.f), 1.5f);
        oval(x - 16, y - 6 + handLift, 5, 8, inkBlack);
        oval(x - 16, y - 6 + handLift, 4, 7, gold);
        oval(x + 16, y - 6 - handLift, 5, 8, inkBlack);
        oval(x + 16, y - 6 - handLift, 4, 7, gold);

        // 大扁奶油鸭嘴
        oval(x, y, 12, 6, inkBlack);
        oval(x, y, 11, 5, beak);
        oval(x, y + 2, 9, 2, shBk);
        dot(x - 4, y - 2, inkBlack); dot(x + 4, y - 2, inkBlack);

        // 眼睛：爆发精神强念时骤亮荧光蓝紫超能力眼！
        if (in.sleeping) {
            box(x - 9, y - 10, 5, 1, inkBlack);
            box(x + 5, y - 10, 5, 1, inkBlack);
        } else if (psychic) {
            oval(x - 6, y - 10, 4, 4, 0x6ce5ff);
            oval(x + 6, y - 10, 4, 4, 0x6ce5ff);
            oval(x - 6, y - 10, 2, 2, 0xffffff);
            oval(x + 6, y - 10, 2, 2, 0xffffff);
        } else if (dittoEyes) {
            drawDittoFace(x, y - 11, 5, melt);
        } else {
            oval(x - 6, y - 10, 4, 4, inkBlack); oval(x - 6, y - 10, 3, 3, 0xffffff); dot(x - 6, y - 10, inkBlack);
            oval(x + 6, y - 10, 4, 4, inkBlack); oval(x + 6, y - 10, 3, 3, 0xffffff); dot(x + 6, y - 10, inkBlack);
        }

        if (in.headache > 0.3f && !psychic) angerMark(x + 16, y - 20);
    }

    // ========================================================================
    // 角色立绘 5：恶作剧耿鬼（全息暗影隐身红眼白牙 + 尖耳背刺 + 吐舌头）
    // ========================================================================
    void charGengar(int x, int y, bool dittoEyes, bool onlyEyes) {
        Ink body = 0x6a43a8, hiP = 0x9164d9, shP = 0x422575, eyeRed = 0xff2b4f;
        bool tongue = (!in.sleeping && !dittoEyes && (in.feed > 0.1f || fmodf(in.t, 6.2f) > 5.3f));

        if (!onlyEyes) {
            // 尖尖恶魔大耳 + 头顶背刺
            tri(x - 16, y - 8, x - 26, y - 31, x - 4, y - 18, inkBlack);
            tri(x - 15, y - 8, x - 24, y - 28, x - 5, y - 17, body);
            tri(x + 16, y - 8, x + 26, y - 31, x + 4, y - 18, inkBlack);
            tri(x + 15, y - 8, x + 24, y - 28, x + 5, y - 17, body);
            tri(x - 6, y - 19, x - 2, y - 27, x + 2, y - 19, body);
            tri(x,     y - 19, x + 5, y - 25, x + 8, y - 18, body);

            // 圆胖恶作剧身躯 + 短胖手脚
            oval(x - 12, y + 20, 6, 5, shP);
            oval(x + 12, y + 20, 6, 5, shP);
            oval(x - 21, y + 5, 6, 5, body);
            oval(x + 21, y + 5, 6, 5, body);
            oval(x, y + 2, 22, 20, inkBlack);
            oval(x, y + 2, 21, 19, body);
            oval(x, y + 9, 17, 10, shP);
            oval(x - 4, y - 7, 13, 8, hiP);
        }

        // 猩红邪魅斜眼 + 锯齿咧嘴雪白大牙（隐身态时在纯黑里漂浮，棱镜效果绝绝子！）
        if (in.sleeping) {
            box(x - 12, y - 5, 6, 1, inkBlack);
            box(x + 7,  y - 5, 6, 1, inkBlack);
            box(x - 6, y + 5, 13, 2, 0xd4d0e6);
        } else if (dittoEyes) {
            drawDittoFace(x, y - 5, 7, false);
        } else {
            // 猩红倒三角邪眼
            tri(x - 15, y - 10, x - 3, y - 4, x - 12, y - 1, eyeRed);
            tri(x + 15, y - 10, x + 3, y - 4, x + 12, y - 1, eyeRed);
            dot(x - 8, y - 5, inkBlack); dot(x + 8, y - 5, inkBlack);
            dot(x - 11, y - 7, 0xff99aa); dot(x + 11, y - 7, 0xff99aa);

            // 招牌咧嘴雪白大牙
            oval(x, y + 6, 15, 6, inkBlack);
            oval(x, y + 6, 14, 5, 0xf8f9ff);
            box(x - 14, y + 1, 29, 3, onlyEyes ? inkBlack : body);
            for (int gx = x - 10; gx <= x + 10; gx += 5)
                box(gx, y + 3, 1, 8, inkBlack);
            if (tongue) {
                oval(x + 2, y + 13, 4, 6, 0xff5484);
                box(x + 2, y + 11, 1, 6, 0xd63664);
            }
        }
    }

    // ========================================================================
    // 角色立绘 6：伊布（支持原版 + 5 大元素进化石形态！）
    // subForm: 0原版 / 1雷伊布 / 2水伊布 / 3火伊布 / 4月亮伊布 / 5仙子伊布
    // ========================================================================
    void charEevee(int x, int y, int form, bool dittoEyes) {
        Ink fur = 0xc68243, hiF = 0xe6a868, shF = 0x8f5623, fluff = 0xfff0cc, shFl = 0xdcc393, eyeC = 0x3b1f12;
        if (form == 1) { fur = 0xffd43b; hiF = 0xfff288; shF = 0xd99c14; fluff = 0xffffff; shFl = 0xd6e6ff; }
        if (form == 2) { fur = 0x45b8e8; hiF = 0x8ae0ff; shF = 0x2277a8; fluff = 0xfff5cf; shFl = 0xd6c38d; }
        if (form == 3) { fur = 0xf06b2e; hiF = 0xff9b5e; shF = 0xb53e14; fluff = 0xffe066; shFl = 0xe0a526; }
        if (form == 4) { fur = 0x262a3d; hiF = 0x3d435e; shF = 0x131624; fluff = 0xffd93b; shFl = 0xffb703; eyeC = 0xff3b4e; }
        if (form == 5) { fur = 0xfff2f6; hiF = 0xffffff; shF = 0xebd3de; fluff = 0xff9ec2; shFl = 0x6ecbff; eyeC = 0x3388e6; }

        bool blink = fmodf(in.t, 4.1f) > 3.9f;
        bool melt = dittoEyes && fmodf(in.t, 5.2f) > 4.95f;
        int tailWag = wave(in.t * 6.5f, 4.0f) + int(in.gust * 7.0f + in.beat * 4.0f);

        // 蓬松大尾巴（右侧狂摇！）
        oval(x + 19, y + 6 - tailWag / 2, 11, 8, inkBlack);
        oval(x + 19, y + 6 - tailWag / 2, 10, 7, fur);
        oval(x + 24, y + 2 - tailWag / 2, 6, 5, fluff);

        // 超级大耳朵（根据进化形态微调！）
        int ew = int(in.gust * 5.0f);
        tri(x - 10, y - 10, x - 24 + ew, y - 31, x - 2, y - 15, inkBlack);
        tri(x - 9,  y - 10, x - 22 + ew, y - 29, x - 3, y - 15, fur);
        tri(x - 10, y - 12, x - 19 + ew, y - 25, x - 6, y - 15, (form == 4) ? fluff : shF);

        tri(x + 10, y - 10, x + 24 + ew, y - 31, x + 2, y - 15, inkBlack);
        tri(x + 9,  y - 10, x + 22 + ew, y - 29, x + 3, y - 15, fur);
        tri(x + 10, y - 12, x + 19 + ew, y - 25, x + 6, y - 15, (form == 4) ? fluff : shF);

        // 身体 + 小脚
        oval(x, y + 12, 14, 11, inkBlack);
        oval(x, y + 12, 13, 10, fur);
        oval(x - 7, y + 22, 4, 2, shF);
        oval(x + 7, y + 22, 4, 2, shF);

        // 标志奶油大围脖毛领（仙子伊布变为粉蓝蝴蝶结飘带！）
        if (form == 5) {
            // 蝴蝶结 + 飘动蓝丝带
            oval(x - 6, y + 4, 5, 4, fluff); oval(x + 6, y + 4, 5, 4, fluff);
            oval(x, y + 4, 3, 3, shFl);
            line(x - 7, y + 6, x - 18, y + 14 + tailWag / 2, shFl, 2);
            line(x + 7, y + 6, x + 18, y + 14 - tailWag / 2, shFl, 2);
        } else if (form != 4) {
            oval(x, y + 5, 15, 8, inkBlack);
            oval(x, y + 5, 14, 7, fluff);
            oval(x - 8, y + 5, 6, 5, fluff);
            oval(x + 8, y + 5, 6, 5, fluff);
            oval(x, y + 8, 10, 3, shFl);
        } else {
            // 月亮伊布酷炫发光金环！
            ring(x - 7, y + 12, 3, fluff);
            ring(x + 7, y + 12, 3, fluff);
        }

        // 圆萌脑袋 + 刘海
        oval(x, y - 7, 14, 12, inkBlack);
        oval(x, y - 7, 13, 11, fur);
        oval(x - 3, y - 12, 8, 4, hiF);
        tri(x - 4, y - 17, x, y - 22, x + 4, y - 17, (form == 3) ? fluff : fur);
        if (form == 4) ring(x, y - 13, 3, fluff); // 月亮伊布额头金环！

        // 水汪汪萌眼
        if (in.sleeping) {
            box(x - 8, y - 7, 4, 1, inkBlack);
            box(x + 5, y - 7, 4, 1, inkBlack);
        } else if (dittoEyes) {
            drawDittoFace(x, y - 8, 5, melt);
        } else {
            for (int s = -1; s <= 1; s += 2) {
                int ex = x + s * 6;
                if (blink) box(ex - 2, y - 7, 5, 1, inkBlack);
                else {
                    oval(ex, y - 7, 3, 4, inkBlack);
                    oval(ex, y - 7, 2, 3, eyeC);
                    dot(ex - 1, y - 9, 0xffffff);
                    dot(ex + 1, y - 5, hiF);
                }
            }
            oval(x - 10, y - 3, 2, 1, inkPink);
            oval(x + 10, y - 3, 2, 1, inkPink);
            dot(x, y - 5, inkBlack);
            if (in.sound > 0.45f) oval(x, y - 2, 3, 2, 0xf2708a);
            else { dot(x - 2, y - 3, inkBlack); dot(x, y - 2, inkBlack); dot(x + 2, y - 3, inkBlack); }
        }
    }

    // ========================================================================
    // 7 大完整互动场景组装
    // ========================================================================

    // 场景 0：皮卡丘 · 星空电光草地
    void scenePikachu() {
        drawSky(0x060a24, 0x242861, 78, 36);
        // 弯月
        int mx = 96 + int(in.tilt * 3);
        oval(mx, 20, 10, 10, 0xffe994);
        oval(mx + 4, 18, 8, 8, 0x0f1438);
        // 远山 + 发光草地
        for (int i = 0; i < 6; ++i) oval(i * 26 - 4 + int(in.tilt * 5), 78, 22, 12 + (i % 2) * 5, 0x16244f);
        box(0, 78, 120, 42, 0x0d2b38);
        for (int y = 79; y < 120; y += 2) box(0, y, 120, 2, mix(0x184f52, 0x05101a, (y - 79) * 6));
        // 底部随音乐跃动的电光小草音浪
        for (int i = 0; i < 15; ++i) {
            int gh = 3 + int((in.sound * 9.0f + in.beat * 6.0f) * (0.5f + 0.5f * sinf(in.t * 8.f + i)));
            box(i * 8 + 2, 118 - gh, 2, gh, (i % 2) ? 0x4be3a8 : 0xffdf59);
        }

        // 滚动的番茄酱瓶（倾斜滚向低处，或投喂时天降！）
        int kx = clampi(88 + int(in.tilt * 26), 14, 106);
        int ky = (in.feed > 0.05f) ? (96 - int(in.feed * 30)) : 96;
        ketchupBottle(kx, ky);

        int px = clampi(58 + int(in.tilt * 24) + wave(in.t * 2.2f, 2.f), 26, 94);
        int py = 67 + wave(in.t * 3.5f, 2.f) - int(in.sound * 8.f + in.beat * 6.f) + int(in.lift * 5.f);
        oval(px, 95, 18, 3, 0x071b24);
        // 十万伏特炫酷锯齿闪电（从身体外圈放射，绝不挡住皮卡丘萌脸！）
        if (in.skill > 0.05f) {
            for (int b = 0; b < 6; ++b) {
                float ang = b * 1.047f + in.t * 3.0f;
                int x0 = px + int(cosf(ang) * 18), y0 = py + int(sinf(ang) * 16);
                int x1 = px + int(cosf(ang + 0.12f) * 32), y1 = py + int(sinf(ang + 0.12f) * 28);
                int x2 = px + int(cosf(ang - 0.16f) * 46), y2 = py + int(sinf(ang - 0.16f) * 42);
                int x3 = px + int(cosf(ang + 0.08f) * 58), y3 = py + int(sinf(ang + 0.08f) * 54);
                line(x0, y0, x1, y1, 0xffe44d, 2);
                line(x1, y1, x2, y2, 0xffffff, 2);
                line(x2, y2, x3, y3, 0xffe44d, 1);
            }
        }
        charPikachu(px, py, in.dittoDisguise);
        // 金色电火花 / 吹气飞舞光点
        for (int i = 0; i < 12; ++i) {
            int sx = (i * 37 + int(in.t * 14 + in.gust * 45)) % 120;
            int sy = 22 + (i * 29) % 72 + wave(in.t * 3 + i, 4);
            star(sx, sy, (in.sound > 0.4f || in.skill > 0.1f) ? 2 : 1, 0xffe866);
        }
        drawFeedHearts(px, py);
        drawSleepZzz(px + 18, py - 14);
    }

    // 场景 1：呆呆兽 · 粉霞微光钓鱼池
    void sceneSlowpoke() {
        drawSky(0x160a2e, 0x6b2f68, 66, 28);
        int mx = 26 + int(in.tilt * 3);
        oval(mx, 24, 12, 12, 0xffc8d8);
        oval(mx, 24, 10, 10, 0xfff0f5);
        // 发光荷叶小池塘
        for (int y = 66; y < 120; ++y) {
            box(0, y, 120, 1, mix(0x2d4078, 0x0a1029, (y - 66) * 4));
            if (y % 5 == 0) box((y * 47 + 19 + int(in.t * 6)) % 126 - 10, y, 10 + (y % 7), 1, 0x5c85c7);
        }
        // 池边发光蘑菇与荷叶
        oval(18 + int(in.tilt * 6), 88, 12, 4, 0x2a7d6f);
        oval(102 + int(in.tilt * 6), 94, 10, 3, 0x2a7d6f);
        oval(12 + int(in.tilt * 5), 67, 6, 4, 0xff6e96); box(10 + int(in.tilt * 5), 69, 4, 6, inkMilk);

        int px = clampi(54 + int(in.tilt * 14), 30, 78);
        int py = 69 + wave(in.t * 1.4f, 1.5f) - int(in.sound * 3.f);
        oval(px + 2, 89, 24, 4, 0x101d42);
        charSlowpoke(px, py, in.dittoDisguise);

        // 慢悠悠泡泡（吹气加速飘散）
        for (int i = 0; i < 10; ++i) {
            int bx = (i * 29 + 15 + int(in.gust * 35)) % 120;
            int by = 114 - (int(in.t * 7 + i * 19) % 52);
            oval(bx, by, 2, 2, 0x8de4ff); dot(bx - 1, by - 1, 0xffffff);
        }
        drawFeedHearts(px - 6, py);
        drawSleepZzz(px + 6, py - 12);
    }

    // 场景 2：百变怪 · 霓虹果冻变身秀（8 种豆豆眼形态！）
    void sceneDitto() {
        drawSky(0x14062b, 0x451a63, 86, 30);
        // 梦幻波点泡泡背景
        for (int i = 0; i < 12; ++i) {
            int bx = (i * 43 + int(in.t * 9 + in.gust * 35)) % 120;
            int by = (i * 23 + 12 + wave(in.t * 1.8f + i, 6)) % 82;
            oval(bx, by, 4 + i % 3, 4 + i % 3, (i % 2) ? 0x61288a : 0x85399c);
        }
        // 底部霓虹舞台 + 16 根随麦克风跳动的彩虹音浪灯条！
        box(0, 86, 120, 34, 0x160a2e);
        box(0, 86, 120, 2, 0xe879f9);
        for (int i = 0; i < 16; ++i) {
            int h = 3 + int((in.sound * 18.0f + in.beat * 12.0f) * (0.45f + 0.55f * sinf(in.t * 9.f + i * 0.7f)));
            Ink col = (i % 3 == 0) ? 0xff70b8 : ((i % 3 == 1) ? 0xc084fc : 0x67e8f9);
            box(4 + i * 7, 114 - h, 5, h, col);
        }

        int px = clampi(60 + int(in.tilt * 22), 26, 94);
        int py = 65 + wave(in.t * 3.0f, 2.f) - int(in.sound * 7.f + in.beat * 5.f);
        oval(px, 93, 22, 4, 0x2c1154);

        // 8 种形态大赏（全部自带灵魂豆豆眼！）
        int f = in.subForm % 8;
        if (f == 0)      charDittoBlob(px, py + 6);
        else if (f == 1) charPikachu(px, py, true);
        else if (f == 2) charSlowpoke(px, py + 4, true);
        else if (f == 3) charLapras(px, py + 3, true);
        else if (f == 4) charPsyduck(px, py, true);
        else if (f == 5) charGengar(px, py, true, false);
        else if (f == 6) charEevee(px, py, 0, true);
        else             pokeballSprite(px, py + 12, 16, true, in.tilt * 4.0f + in.t * 2.0f);

        // 摇骰子变身粉色大烟雾！
        if (in.skill > 0.05f) {
            int spread = int((1.0f - in.skill) * 28.0f);
            for (int i = 0; i < 10; ++i) {
                float a = i * 0.628f + in.t * 4.f;
                int sx = px + int(cosf(a) * (10 + spread));
                int sy = py + int(sinf(a) * (8 + spread * 0.8f));
                oval(sx, sy, 8, 7, (i % 2) ? 0xf5a6ff : 0xffffff);
            }
        }
        drawFeedHearts(px, py);
        drawSleepZzz(px + 18, py - 12);
    }

    // 场景 3：拉普拉斯 · 极光物理倾斜海面 + 绝对零度结冰
    void sceneLapras() {
        bool frozen = (in.skill > 0.05f);
        drawSky(0x030b24, 0x0e335c, 64, 32);
        // 绚丽极光帘幕
        for (int x = 0; x < 120; x += 3) {
            int ay = 18 + wave(x * 0.06f + in.t * 1.3f, 8.f);
            int ah = 14 + wave(x * 0.1f - in.t * 1.8f, 5.f);
            Ink ac = mix(0x2ef2b8, 0x7b5cf5, (x * 2) % 256);
            box(x, ay, 2, ah, mix(ac, 0x081e40, 120));
        }
        // 远景小冰山
        tri(8 + int(in.tilt * 4), 68, 22 + int(in.tilt * 4), 46, 36 + int(in.tilt * 4), 68, 0x6ec3e8);
        tri(22 + int(in.tilt * 4), 46, 36 + int(in.tilt * 4), 68, 24 + int(in.tilt * 4), 68, 0xc7f2ff);

        // 真实重力物理倾斜海面（结冰时冻死！）
        float slope = in.waterTilt * 0.38f;
        int px = clampi(58 + int(in.waterTilt * 16), 30, 88);
        int py = 65 + int((px - 60) * slope * 0.5f) - int(in.sound * 5.f);
        charLapras(px, py, in.dittoDisguise);

        // 前景半透明双层海浪（包裹住拉普拉斯水线，立体感超强！）
        for (int x = 0; x < 120; ++x) {
            int wv = frozen ? 0 : wave(x * 0.11f + in.t * 2.8f, 2.0f + in.gust * 5.0f);
            int ySurf = clampi(77 + int((x - 60) * slope) + wv, 44, 114);
            Ink surfC = frozen ? 0xd9fbff : 0x6ee7ff;
            Ink bodyC = frozen ? 0x52c4eb : 0x104d82;
            box(x, ySurf, 1, 2, surfC);
            if (ySurf + 2 < 120) box(x, ySurf + 2, 1, 118 - ySurf, bodyC);
        }
        // 结冰冰裂高光 / 平时水下鱼群光点
        if (frozen) {
            line(18, 86, 48, 96, 0xffffff, 1);
            line(48, 96, 74, 88, 0xffffff, 1);
            line(74, 88, 102, 102, 0xc7f8ff, 1);
        } else {
            for (int i = 0; i < 8; ++i) {
                int fx = (i * 37 + int(in.t * 12)) % 120;
                int fy = 88 + (i * 11) % 26;
                box(fx, fy, 4, 2, 0x59e0ff); dot(fx - 1, fy, 0xffffff);
            }
        }
        // 吹气雪花 / 音乐音符
        if (in.gust > 0.1f || frozen) {
            for (int i = 0; i < 12; ++i) {
                int sx = (i * 31 + int(in.t * 20 + in.gust * 45)) % 120;
                int sy = (i * 19 + int(in.t * 24)) % 110;
                snowflake(sx, sy, (i % 2) + 1, 0xe0fbff);
            }
        }
        if (in.sound > 0.4f) {
            musicNote(px - 26, py - 24 - int(in.sound * 10), 0x80ffff);
            musicNote(px - 36, py - 14 - int(in.beat * 8), 0xffe066);
        }
        drawFeedHearts(px - 10, py - 12);
        drawSleepZzz(px, py - 26);
    }

    // 场景 4：可达鸭 · 荷塘超能力实验室（头痛蓄力 + 失重精神强念！）
    void scenePsyduck() {
        bool psychic = (in.skill > 0.05f);
        drawSky(psychic ? 0x1c073d : 0x09162e, psychic ? 0x571a8a : 0x1b455e, 82, 30);

        // 爆发精神强念：同心粉紫/青蓝超能力光波！
        if (psychic) {
            for (int i = 0; i < 4; ++i) {
                int r = (int(in.t * 48.f) + i * 16) % 62 + 8;
                ring(60, 56, r, (i % 2) ? 0xd966ff : 0x66e0ff);
            }
        }
        // 池塘与木桥地面
        box(0, 82, 120, 38, 0x123247);
        box(0, 84, 120, 8, 0x5c3c28);
        for (int x = 4; x < 120; x += 12) box(x, 84, 1, 8, 0x3b2316);

        // 左上角头痛能量小条
        box(8, 8, 34, 6, inkBlack);
        box(9, 9, 32, 4, 0x262945);
        int fillW = int((psychic ? 1.0f : in.headache) * 32.0f);
        box(9, 9, fillW, 4, (fillW > 22) ? 0xff477e : 0xc066ff);

        // 可达鸭位置：精神强念时失重浮空到玻璃正中央！
        int px = clampi(60 + int(in.tilt * (psychic ? -16.f : 18.f)), 26, 94);
        int py = psychic ? (54 + wave(in.t * 4.5f, 4.f)) : (67 + wave(in.t * 2.5f, 1.5f) - int(in.sound * 5.f));
        if (!psychic) oval(px, 92, 18, 3, 0x091c2b);
        charPsyduck(px, py, in.dittoDisguise);

        // 精神强念失重漂浮碎石 & 悬浮小精灵球（反重力随倾斜飘移！）
        if (psychic) {
            for (int i = 0; i < 6; ++i) {
                float a = in.t * 2.2f + i * 1.047f;
                int rx = 60 + int(cosf(a) * 38 - in.tilt * 14);
                int ry = 56 + int(sinf(a) * 32 - in.lift * 10);
                if (i == 0) pokeballSprite(rx, ry, 6, false, in.t * 3.f);
                else { oval(rx, ry, 4, 3, 0x7c8aa6); dot(rx - 1, ry - 1, 0xd966ff); }
            }
        }
        drawFeedHearts(px, py - 8);
        drawSleepZzz(px + 16, py - 18);
    }

    // 场景 5：恶作剧耿鬼 · 幽灵暗影剧场（隐身红眼白牙 + 捉迷藏 + 影子球！）
    void sceneGengar() {
        // 极深纯黑暗影底（放进 30mm 棱镜里耿鬼隐身红眼白牙效果直接封神！）
        drawSky(0x04020d, 0x1a0936, 92, 22);
        // 幽月
        oval(95 + int(in.tilt * 2), 20, 11, 11, 0x452b73);
        oval(95 + int(in.tilt * 2), 20, 9, 9, 0xd6c7ff);
        // 底部紫雾暗影漩涡
        oval(60, 98, 42 + wave(in.t * 2.f, 4.f), 9, 0x260d4d);
        oval(60, 98, 26, 5, 0x421882);

        // 6 团旋转幽蓝/紫红鬼火（吹气时被吹散！）
        for (int i = 0; i < 6; ++i) {
            float a = in.t * 1.6f + i * 1.047f;
            int fx = 60 + int(cosf(a) * (42 + in.gust * 16) + in.gust * 18);
            int fy = 58 + int(sinf(a) * 28);
            Ink fc = (i % 2) ? 0x69f0ff : 0xd966ff;
            oval(fx, fy, 3, 4, fc);
            oval(fx, fy - 2, 2, 2, 0xffffff);
        }

        // 捉迷藏动画：轻敲钻进底影，再从另一侧探头坏笑！
        bool hiding = (in.gengarHide > 0.05f);
        int px = clampi(60 + int(in.tilt * 22), 26, 94);
        int py = 62 + wave(in.t * 3.0f, 3.f) - int(in.sound * 6.f);
        if (hiding) {
            if (in.gengarHide > 0.55f) py += int((1.0f - in.gengarHide) * 70.0f);
            else { px = (px < 60) ? 94 : 26; py = 86 + int(in.gengarHide * 18.0f); }
        }
        // 全息隐身彩蛋：无大招/无吹气时周期性隐身，只露红眼白牙！
        bool onlyEyes = (!hiding && in.skill < 0.05f && in.gust < 0.15f && in.sound < 0.5f &&
                         !in.sleeping && fmodf(in.t, 7.0f) > 4.2f);
        charGengar(px, py, in.dittoDisguise, onlyEyes);

        // 影子球紫黑能量轰炸（移至右上侧悬浮蓄力，完整露出耿鬼猩红邪眼与咧嘴大白牙！）
        if (in.skill > 0.05f) {
            int bx = clampi(px + 27, 20, 100), by = py - 8 + wave(in.t * 10.f, 2.f);
            int br = 8 + int(in.skill * 4.0f) + wave(in.t * 20.f, 1.5f);
            oval(bx, by, br + 3, br + 3, 0xc04dff);
            oval(bx, by, br, br, 0x2b064f);
            oval(bx - 2, by - 2, hi(2, br / 3), hi(2, br / 3), 0xf0abfc);
            ring(bx, by, br + 5, 0x9b5de5);
            for (int i = 0; i < 6; ++i) {
                float a = in.t * 6.f + i * 1.047f;
                star(bx + int(cosf(a) * (br + 8)), by + int(sinf(a) * (br + 8)), 2, 0xe879f9);
            }
        }
        drawFeedHearts(px, py - 10);
        drawSleepZzz(px + 18, py - 14);
    }

    // 场景 6：伊布 · 星愿花海进化祭坛（5 大元素进化石抽卡！）
    void sceneEevee() {
        int form = in.subForm % 6;
        Ink skyTop = (form == 4) ? 0x05061a : 0x160b30;
        Ink skyBot = (form == 5) ? 0x702d66 : ((form == 2) ? 0x164d75 : 0x45265c);
        drawSky(skyTop, skyBot, 84, 34);

        // 发光星愿花海地面 + 进化光阵
        box(0, 84, 120, 36, 0x122630);
        for (int i = 0; i < 16; ++i) {
            int fx = (i * 19 + 5 + int(in.tilt * 6)) % 120;
            int fy = 88 + (i * 11) % 28;
            Ink fc = (i % 3 == 0) ? 0xff9ec4 : ((i % 3 == 1) ? 0xffe066 : 0x99f6e4);
            oval(fx, fy, 2, 1, fc); dot(fx, fy, 0xffffff);
        }

        int px = clampi(60 + int(in.tilt * 20), 26, 94);
        int py = 67 + wave(in.t * 3.0f, 2.f) - int(in.sound * 7.f + in.beat * 5.f);
        // 扁平透视星光魔法阵投影
        oval(px, 95, 24, 5, (form == 4) ? 0x6b581a : 0x5c368a);
        oval(px, 95, 21, 3, (form == 4) ? 0x262110 : 0x251442);
        oval(px, 95, 16, 2, (form == 4) ? 0xffd93b : 0xf4b6ff);

        // 元素进化光柱 & 掉落元素进化石！
        if (in.skill > 0.05f) {
            Ink beamC = (form == 1) ? 0xffe44d : (form == 2) ? 0x5ce1ff : (form == 3) ? 0xff6e3b :
                        (form == 4) ? 0xffd93b : 0xff9ec4;
            int bw = int(in.skill * 24.0f) + 4;
            box(px - bw / 2, 0, bw, 96, mix(beamC, 0xffffff, 110));
            // 菱形发光进化石
            int sy = 20 + int((1.0f - in.skill) * 28.0f);
            tri(px, sy - 7, px - 6, sy, px + 6, sy, beamC);
            tri(px, sy + 7, px - 6, sy, px + 6, sy, 0xffffff);
        }

        charEevee(px, py, form, in.dittoDisguise);

        // 飘落花瓣 / 元素专属粒子（吹气满屏飞舞！）
        for (int i = 0; i < 12; ++i) {
            int fx = (i * 33 + int(in.t * 11 + in.gust * 48)) % 120;
            int fy = (i * 21 + int(in.t * 14)) % 108;
            if (form == 5) heart(fx, fy, 0xff8ab8);
            else if (form == 1) star(fx, fy, 1, 0xffe85c);
            else if (form == 2) { oval(fx, fy, 2, 2, 0x7ce8ff); dot(fx - 1, fy - 1, 0xffffff); }
            else if (form == 3) oval(fx, 112 - fy, 2, 3, 0xff7b3b);
            else oval(fx, fy, 2, 1, (i % 2) ? 0xffb3d1 : 0xffe699);
        }
        drawFeedHearts(px, py - 8);
        drawSleepZzz(px + 18, py - 14);
    }

    // 精灵球弹出转场光效
    void drawTransition() {
        if (in.transition <= 0.02f) return;
        int r = 8 + int(sinf(in.transition * 3.14159f) * 24.0f);
        pokeballSprite(60, 60, r, false, in.t * 8.0f);
        if (in.transition > 0.4f && in.transition < 0.7f) {
            ring(60, 60, r + 6, 0xffffff);
            star(30, 30, 3, 0xfff6a8);
            star(90, 32, 3, 0xfff6a8);
            star(88, 88, 2, 0xffffff);
        }
    }

    void paint(int scene) {
        int s = ((scene % 7) + 7) % 7;
        switch (s) {
            case 0: scenePikachu();  break;
            case 1: sceneSlowpoke(); break;
            case 2: sceneDitto();    break;
            case 3: sceneLapras();   break;
            case 4: scenePsyduck();  break;
            case 5: sceneGengar();   break;
            default: sceneEevee();   break;
        }
        drawTransition();
    }
};

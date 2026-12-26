#include <Arduino.h>
#include <Preferences.h>
#include <esp32c3/rom/rtc.h>
#include <esp_system.h>
#include <LovyanGFX.hpp>
#include "pin_config.h"
#include "microphone.h"
#include "hd_engine.h"
#include "display_pipe.h"
#include "button.h"
#include "guide_image.h"
#include "guide_shake.h"
#include <freertos/timers.h>

Microphone mic;

class BenchLCD : public lgfx::LGFX_Device {
    lgfx::Bus_SPI bus;
    lgfx::Panel_ST7789 panel;
public:
    BenchLCD() {
        auto b = bus.config();
        b.spi_host = SPI2_HOST;
        b.spi_mode = 0;
        b.freq_write = 40000000;
        b.pin_sclk = TFT_SCLK_PIN;
        b.pin_mosi = TFT_MOSI_PIN;
        b.pin_miso = -1;
        b.pin_dc = TFT_DC_PIN;
        bus.config(b);
        panel.setBus(&bus);
        auto p = panel.config();
        p.pin_cs = TFT_CS_PIN;
        p.pin_rst = TFT_RST_PIN;
        p.panel_width = p.panel_height = 240;
        p.readable = false;
        p.invert = true;
        p.rgb_order = false;
        p.bus_shared = false;
        panel.config(p);
        setPanel(&panel);
    }
} lcd;

HdPokemonEngine hd;
DisplayPipe display;
lgfx::LGFX_Sprite* canvas=&hd.frameBuffer();
bool buffered = false;
bool online = false;
uint8_t who = 0;
const char* status = "NO DEVICE";
float accel[3] = {}, gyro[3] = {};
uint32_t reportAt = 0;
uint32_t sceneStart = 0, lastSwitch = 0, busRetries = 0;

constexpr int SCENE_COUNT = HD_PET_COUNT;
const char* SCENE_NAMES[SCENE_COUNT] = {
    "Pikachu", "Slowpoke", "Ditto", "Lapras", "Psyduck",
    "Gengar", "Eevee", "Squirtle", "Jigglypuff", "Snorlax", "Totodile"
};

int scene = 0;
bool diagnostics = false, opening = false, autoCycle = true, showBg = true;

uint8_t orientation = LCD_ROTATION;
Preferences settings;
bool saveSettings = false;
uint8_t savedTank=0;  // 0 = normal boot, 1..SCENE_COUNT = tank + return scene


#include "impacts.h"
#include "flip.h"
FlipSwitch flip;
bool aquarium=false, flipRequested=false;
float tilt=0,lift=0,gust=0,waterTilt=0,waterVel=0;
bool sleeping=false;
uint32_t lastPhysMs=0, lastHand=0;
Gesture input=Quiet;
Impacts impacts;
BreathBuffer breath;
TankBreath tankBreath;
Life::Hit pendingHit,confirmedHit;
struct Motion {
    float a[3],g[3];
    uint32_t ms,retries,checks,rejected;
    bool ok;
    uint8_t id;
    const char* state;
};
QueueHandle_t readings;
bool traceFrames=false;
// Only enabled during explicit serial tracing. Replay a single impulse on
// the next sample, without changing the measured tilt or the flip detector.
bool testTap=false,testBlow=false;
uint32_t testAt=0,firstEdge=0;
BootButton button;
QueueHandle_t releases=nullptr;
volatile uint32_t holdMs=0;
GuideShake guideMotion;
bool inGuide=false, guideEdge=false, guideDirty=false;
bool guideEnabled=false;
uint32_t guideAt=0, replayStart=0;
bool replayShake=false;
char replayProfile='Y';

uint32_t sampleBoot(){
    uint32_t now=millis();
    uint32_t duration=button.read(now,digitalRead(9)==LOW);
    holdMs=button.down?now-button.downAt:0;
    return duration;
}

void startButton(){
    releases=xQueueCreate(3,sizeof(uint32_t));
    if(!releases)return;
    auto timer=xTimerCreate("boot",pdMS_TO_TICKS(10),pdTRUE,nullptr,[](TimerHandle_t){
        uint32_t duration=sampleBoot();
        if(duration)xQueueSend(releases,&duration,0);
    });
    if(timer && xTimerStart(timer,0)==pdPASS)return;
    if(timer)xTimerDelete(timer,0);
    vQueueDelete(releases);
    releases=nullptr;
}

void setView(uint8_t value) {
    display.sync();
    orientation = value & 7;
    lcd.setRotation(orientation);
    if (saveSettings) settings.putUChar("view", orientation);
}

// LovyanGFX for this ST7789 uses bit 2 for a vertical flip. Compose it
// with a half turn to reflect logical X while keeping the top edge fixed.
void mirrorView() { setView(orientation ^ 6); }
void reportView(){
    Serial.printf("[VIEW] current=%u saved=%u\n",orientation,
        saveSettings?settings.getUChar("view",LCD_ROTATION):255);
}

void toggleBgMode() {
    showBg = !showBg;
    if (saveSettings) settings.putBool("showBg", showBg);
    Serial.printf("[BG] Mode -> %s\n", showBg ? "3D Diorama Scene" : "Pure Black Hologram");
}

void switchScene(int target,uint32_t now,bool randomDisguise=true){
    guideMotion.clear();
    impacts.tank=TankMotion{};
    tankBreath=TankBreath{};
    scene=target%SCENE_COUNT;
    lastHand=lastSwitch=sceneStart=now;
    opening=diagnostics=sleeping=aquarium=false;
    impacts.ready=impacts.pending=false;
    pendingHit=confirmedHit=Life::Hit{};
    breath.queued=false;
    testTap=testBlow=false;
    firstEdge=0;
    input=Quiet;
    hd.world.reset(scene,0,randomDisguise && esp_random()%5==0);
    Serial.printf("[SCENE] %s disguise=%d\n",SCENE_NAMES[scene],hd.world.impostor);
}

void toggleAquarium(uint32_t now){
    bool enter=!aquarium;
    switchScene(scene,now,false);
    aquarium=enter;
    if(enter)hd.world.startTank(scene);
    Serial.printf("[TANK] active=%d pet=%s\n",aquarium,SCENE_NAMES[scene]);
}

namespace sensor {
float accel[3]={},gyro[3]={};
uint8_t addr=0,who=0;
bool calibrated=false;
const char* status="NO DEVICE";
// Counters distinguish bus failures from complete but corrupt samples.
volatile uint32_t sampleCount=0, wireErrors=0, badBursts=0, implausible=0;
volatile uint32_t cycles=0, failed=0, overflow=0, gaps=0;
volatile uint32_t maxGapMs=0;

void correctGyro() {
    static float bias[3] = {}, anchor[3] = {};
    static int count = 0;
    if (!calibrated) {
        float magnitude = 0;
        bool stable = true;
        for (int i = 0; i < 3; i++) {
            magnitude += accel[i] * accel[i];
            if (fabsf(gyro[i]) > 22 || (count && (fabsf(gyro[i] - bias[i]) > 5 ||
                fabsf(accel[i] - anchor[i]) > 0.09f))) stable = false;
        }
        if (!stable || !FlipSwitch::gravityInRange(magnitude)) { count = 0; return; }
        ++count;
        for (int i = 0; i < 3; i++) {
            if (count == 1) anchor[i] = accel[i];
            bias[i] += (gyro[i] - bias[i]) / count;
        }
        calibrated = count >= 32;
    }
    if (calibrated) for (int i = 0; i < 3; i++) gyro[i] -= bias[i];
}

// LGFX has bounded STOP recovery. IDF's master driver stalled for 1024 ms
// on this C3 despite a 12 ms transfer timeout. Keep setup and retries slow.
constexpr uint32_t setupHz=100000;
volatile uint32_t busHz=400000, recovered=0;
uint32_t transferHz=setupHz;
bool readRegs(uint8_t reg, uint8_t* dest, size_t count) {
    if(lgfx::i2c::transactionWriteRead(0,addr,&reg,1,dest,count,transferHz).has_value())return true;
    ++wireErrors;return false;
}

bool setReg(uint8_t reg, uint8_t value) {
    const uint8_t bytes[]={reg,value};
    return lgfx::i2c::transactionWrite(0,addr,bytes,sizeof bytes,setupHz).has_value();
}

bool probe() {
    status = "NO DEVICE";
    for (uint8_t a : {0x68, 0x69}) {
        addr = a;
        uint8_t id;
        if (!readRegs(0x75, &id, 1)) continue;
        who = id;
        if (id != 0x68 && id != 0x70) { status = "CHECK ID"; continue; }
        status = "INIT ERROR";
        if (!setReg(0x6B, 0x01)) return false;
        delay(100);
        if (!setReg(0x6C, 0) || !setReg(0x1A, 3) || !setReg(0x1B, 0) || !setReg(0x1C, 0)) return false;
        if (id == 0x70 && !setReg(0x1D, 3)) return false;
        uint8_t power;
        if (!readRegs(0x6B, &power, 1) || (power & 0x40)) return false;
        return true;
    }
    return false;
}

bool sample() {
    ++sampleCount;
    uint8_t raw[14];
    if (!readRegs(0x3B, raw, sizeof raw)) return false;
    // Intermittent breadboard contact can leave SDA high for part of a read.
    // A complete byte count alone does not catch a repeated FF / 00 suffix.
    for(int j=0;j<=10;j++){
        if((raw[j]==0xff || raw[j]==0) && raw[j]==raw[j+1] &&
            raw[j]==raw[j+2] && raw[j]==raw[j+3]){ ++badBursts; return false; }
    }
    auto wordAt = [&](int i) { return int16_t((uint16_t(raw[i]) << 8) | raw[i + 1]); };
    for (int i = 0; i < 3; ++i) {
        accel[i] = wordAt(2 * i) / 16384.f;
        gyro[i] = wordAt(8 + 2 * i) / 131.f;
    }
    return true;
}

// Confirm sharp changes with two nearby reads. A single corrupted I2C burst can
// have a valid length. Keep the middle value per axis instead of losing all taps
// shorter than the normal sampling period.
float median(float x,float y,float z){
    return fmaxf(fminf(x,y),fminf(fmaxf(x,y),z));
}
uint32_t checks=0,rejected=0;
bool confirmed(const Motion& prev){
    if(!sample())return false;
    float a[3],g[3],b[3],h[3];
    bool verify=!prev.ms;
    for(int i=0;i<3;i++){
        a[i]=accel[i];g[i]=gyro[i];
        if(fabsf(a[i]-prev.a[i])>.095f || fabsf(g[i]-prev.g[i])>32)verify=true;
    }
    if(!verify)return true;
    ++checks;
    if(!sample())return false;
    for(int i=0;i<3;i++){b[i]=accel[i];h[i]=gyro[i];}
    if(!sample())return false;
    bool bad=false;
    for(int i=0;i<3;i++){
        accel[i]=median(a[i],b[i],accel[i]);
        gyro[i]=median(g[i],h[i],gyro[i]);
        if(fabsf(a[i]-accel[i])>.15f)bad=true;
    }
    if(bad)++rejected;
    float norm=accel[0]*accel[0]+accel[1]*accel[1]+accel[2]*accel[2];
    // A truncated Y/Z pair can look like a tap. Ignore near-freefall samples,
    // but allow high rotation during a deliberate shake.
    if(norm<.32f && fabsf(gyro[0])+fabsf(gyro[1])+fabsf(gyro[2])<80){++implausible;return false;}
    return true;
}

// The bus has one owner. Publish copies instead of sharing mutable IMU registers.
void run(void*){
    Motion r{};
    uint32_t lastGood=0;
    while(lgfx::i2c::init(0,IMU_SDA,IMU_SCL).has_error()){
        r.state="INIT ERROR";
        r.ms=millis();
        ++cycles;++failed;
        if(xQueueSend(readings,&r,0)!=pdTRUE)++overflow;
        delay(250);
    }
    unsigned failures=0,attempts=0,misses=0;
    for(;;){
        // A single lost burst used to cost a 250 ms sleep plus a 100 ms
        // full wake sequence. Retry the configured device first.
        transferHz=setupHz;
        if(!r.ok)r.ok=(lastGood && failures<2) || probe();
        if(r.ok){
            transferHz=busHz;
            r.ok=confirmed(r);
            if(!r.ok)++misses;
            if(++attempts>=128 || misses>=16){
                if(misses>=16)busHz=setupHz;
                attempts=misses=0;
            }
            transferHz=setupHz;
            for(int i=0;!r.ok && i<4;i++){
                r.retries++;delay(1+i);r.ok=confirmed(r);
            }
            if(!r.ok)status="READ ERROR";
            else{
                if(failures)++recovered;
                status="OK";
                correctGyro();
                for(int i=0;i<3;i++){r.a[i]=accel[i];r.g[i]=gyro[i];}
            }
        }
        r.checks=checks;r.rejected=rejected;r.ms=millis();r.id=who;r.state=status;
        ++cycles;
        if(!r.ok){++failed;++failures;}
        else{
            failures=0;
            if(lastGood){
                uint32_t gap=r.ms-lastGood;
                if(gap>140)++gaps;
                if(gap>maxGapMs)maxGapMs=gap;
            }
            lastGood=r.ms;
        }
        if(xQueueSend(readings,&r,0)!=pdTRUE)++overflow;
        // Resume probing sooner after a transient fault. Each failed probe is
        // still rate-limited so a disconnected sensor cannot monopolize CPU.
        delay(r.ok?10:(failures<3?12:250));
    }
}
}

void drawDiagnostics(lgfx::LGFXBase& g) {
    constexpr uint16_t blue = 0x5DFF, mint = 0x5FF5, dim = 0x31C8;
    g.fillScreen(TFT_BLACK);
    g.drawRect(0, 0, 240, 240, TFT_WHITE);
    g.setTextSize(2);
    g.setTextColor(blue);
    g.setCursor(12, 12);
    g.print("ALLSTAR 11");
    g.fillRect(169, 13, 17, 12, TFT_RED);
    g.fillRect(189, 13, 17, 12, TFT_GREEN);
    g.fillRect(209, 13, 17, 12, TFT_BLUE);
    g.setCursor(12, 40);
    if (!online) {
        g.setTextColor(TFT_ORANGE);
        g.printf("MPU %s", status);
        g.setTextColor(TFT_WHITE);
        g.setCursor(12, 80);
        g.print("SDA 0    SCL 1");
        g.setCursor(12, 110);
        g.printf("Retry 250ms %lus", (unsigned long)(millis() / 1000));
    } else {
        g.setTextColor(mint);
        g.printf("MPU OK %s", who == 0x70 ? "6500" : "6050");
        g.setTextSize(1);
        g.setTextColor(TFT_WHITE);
        g.setCursor(13, 63);
        g.print("AXIS    ACC(g)   GYRO(deg/s)");
        g.setTextSize(2);
        for (int i = 0; i < 3; ++i) {
            g.setCursor(12, 78 + i * 19);
            g.printf("%c  %+5.2f  %+6.1f", 'X' + i, accel[i], gyro[i]);
        }
    }
    uint16_t hue = mic.violet ? 0xE37F : mint;
    g.drawFastHLine(12, 141, 216, dim);
    g.setTextColor(hue);
    g.setCursor(12, 156);
    g.printf("MIC %s", mic.state());
    g.setTextColor(TFT_WHITE);
    g.setCursor(12, 181);
    g.printf("%4.0f dBFS", mic.db);
    for (int i = 0; i < 18; ++i)
        g.fillRect(12 + i * 8, 209, 6, 12, i < int(18 * mic.level) ? hue : dim);
    const int x = 191, y = 189;
    g.drawCircle(x, y, 36, dim);
    if (online) {
        g.drawFastHLine(x - 31, y, 63, dim);
        g.drawFastVLine(x, y - 31, 63, dim);
    }
    int dx = online ? int(23 * constrain(accel[0], -1.f, 1.f)) : 0;
    int dy = online ? int(23 * constrain(accel[1], -1.f, 1.f)) : 0;
    g.drawCircle(x, y, 7 + int(27 * mic.level), hue);
    g.fillCircle(x + dx, y - dy, 4 + int(6 * mic.level), hue);
}

uint32_t countChecks=0,countRejected=0;
Gesture gestures(){
    Gesture found=Quiet;
    confirmedHit=Life::Hit{};
    Motion r;
    while(readings && xQueueReceive(readings,&r,0)==pdTRUE){
        countChecks=r.checks;countRejected=r.rejected;
        online=r.ok;who=r.id;busRetries=r.retries;status=r.state;
        if(!online || millis()-r.ms>140){
            tankBreath.ready=false;
            // Drop a broken sequence without requiring a fresh 550 ms pause
            // in the aquarium. Preserve the lock when exiting the guide.
            guideMotion.clear(inGuide || guideMotion.locked || (!aquarium && (guideEnabled || traceFrames)));
            flip.timing=impacts.ready=impacts.pending=false;
            found=Quiet;
            continue;
        }
        for(int i=0;i<3;i++){accel[i]=r.a[i];gyro[i]=r.g[i];}
        if(traceFrames && replayShake && int32_t(r.ms-replayStart)>=0){
            uint32_t elapsed=r.ms-replayStart;
            if(replayProfile=='V'){
                // Gentle 1 Hz wrist motion, then a stop and a delayed set-down.
                if(elapsed<GuideShake::entryMs+500){
                    r.a[2]+=.21f*sinf(elapsed*.0062832f);
                    r.g[0]+=55.f*cosf(elapsed*.0062832f);
                }else if(elapsed>=7500 && elapsed<7700)
                    r.a[2]+=.73f*sinf((elapsed-7500)*.031416f);
                else if(elapsed>=7700)replayShake=false;
            }else if(replayProfile=='E'){
                if(elapsed<650)r.a[2]+=.23f*sinf(elapsed*.019f);
                else replayShake=false;
            }else if(elapsed>=(replayProfile=='Z'?9200u:replayProfile=='S'?4800u:5500u))replayShake=false;
            else r.a[2]+=.65f*sinf(elapsed*.019f);
        }
        if(aquarium)tankBreath.sample(r.ms,r.a,r.g);
        if(inGuide){
            flip.last=r.ms;
            if(guideMotion.read(r.ms,r.a,r.g,true))guideEdge=true;
            continue;
        }
        bool wasHeld=flip.held;
        if(flip.read(r.ms,r.a,r.g,!diagnostics && !sleeping))flipRequested=true;
        if(diagnostics || r.ms-lastSwitch<550 || millis()-lastSwitch<550){
            impacts.ready=impacts.pending=false;
            continue;
        }
        if(flip.held || wasHeld){
            guideMotion.clear();
            impacts.ready=impacts.pending=false;
            impacts.impulse=r.ms;
            found=Quiet;
            continue;
        }
        if(testTap && int32_t(r.ms-testAt)>=0){
            testTap=false;
            r.a[0]+=.36f;
        }
        if((guideEnabled || traceFrames) && !sleeping && guideMotion.read(r.ms,r.a,r.g,false))guideEdge=true;
        if(flip.inverted){
            impacts.pending=impacts.ready=false;
            impacts.impulse=r.ms;
            found=Quiet;continue;
        }
        // In the tank the five-second guide timer is a passive observer.
        // It must not consume pending knocks or emit its own short shake.
        if(guideMotion.locked || (!aquarium && guideMotion.sustained())){
            impacts.pending=impacts.ready=false;
            impacts.impulse=r.ms;
            if(!guideMotion.locked && guideMotion.phase==2 && guideMotion.stroke==r.ms && r.ms-impacts.shake>=900){
                impacts.shake=r.ms;
                found=Shake;
                confirmedHit=hd.world.hitAt((r.ms-sceneStart)*.001f);
            }else if(found!=Shake)found=Quiet;
            continue;
        }
        bool prior=impacts.pending && r.ms-impacts.last<=140;
        Gesture g=impacts.read(r.ms,r.a,r.g,aquarium);
        if(g==Shake || (found!=Shake && g!=Quiet)){
            found=g;
            confirmedHit=g==Shake?hd.world.hitAt((r.ms-sceneStart)*.001f):pendingHit;
        }
        if(impacts.pending && (!prior || g==Tap)){
            firstEdge=r.ms;
            pendingHit=hd.world.hitAt((r.ms-sceneStart)*.001f);
        }
    }
    static bool wind=false;
    static uint32_t lastWind=0,lastClap=0;
    bool clap=mic.takeDoubleClap();
    mic.takeLoudShout();
    if(inGuide || guideEdge)return Quiet;
    uint32_t now=millis();
    if(online && now-flip.last>140){
        online=false;
        status="STALE";
        flip.timing=impacts.ready=impacts.pending=false;
        found=Quiet;
    }
    bool blow=mic.blowing && !wind && now-lastWind>1900;
    if(testBlow){blow=true;testBlow=false;firstEdge=testAt;}
    wind=mic.blowing;
    bool blocked=diagnostics || flipRequested || flip.inverted || flip.held ||
                 found!=Quiet || impacts.pending || now-impacts.impulse<=500;
    bool accepted=aquarium
        ? tankBreath.read(now,blow,blocked || !online || now-lastSwitch<550 || impacts.tank.settling)
        : breath.read(now,lastSwitch,blow,blocked);
    if(accepted){
        lastWind=now;
        return Blow;
    }
    if(diagnostics || now-lastSwitch<550)return Quiet;
    // Knocks also reach the microphone. Ignore that acoustic echo.
    if(found==Quiet && now-impacts.impulse>500){
        if(clap && !wind && now-lastClap>1150){lastClap=now;return ClapTwice;}
    }
    return found;
}

void toggleGuide(uint32_t now){
    Serial.printf("[GUIDE] open=%d elapsed=%lu tank=%d scene=%d\n",!inGuide,
        (unsigned long)guideMotion.progress(),aquarium,scene);
    if(!inGuide)guideAt=now;
    else{
        sceneStart+=now-guideAt;
        lastSwitch+=now-guideAt;
        lastHand=lastPhysMs=now;
    }
    inGuide=!inGuide;guideDirty=inGuide;
    tankBreath.waiting=false;
    guideMotion.clear(true);
    guideEdge=flipRequested=flip.timing=impacts.ready=impacts.pending=breath.queued=false;
    impacts.impulse=now;
    confirmedHit=pendingHit=Life::Hit{};
    input=Quiet;firstEdge=0;
}

void controls(uint32_t now){
    if(flipRequested){flipRequested=false;toggleAquarium(now);}
    uint32_t duration=0;
    if(releases)xQueueReceive(releases,&duration,0);
    else duration=sampleBoot();
    if(guideEdge || (inGuide && (duration || now-guideAt>=180000))){
        toggleGuide(now);return;
    }
    if(inGuide){
        while(Serial.available()){
            int c=Serial.read();
            if(c=='Y' && traceFrames){replayProfile='E';replayStart=millis();replayShake=true;}
            if(c=='P'){traceFrames=replayShake=false;}
        }
        return;
    }
    if(duration){
        if(duration>=5000){mirrorView();reportView();}
        else if(duration>=2500){
            if(diagnostics)switchScene(scene,now,false);
            else{opening=aquarium=false;diagnostics=true;}
        }else if(duration>=900)setView((orientation&4)|((orientation+1)&3));
        else if(aquarium)toggleAquarium(now);
        else switchScene(diagnostics?scene:scene+1,now);
    }
    while(Serial.available()){
        int c=Serial.read();
        // Enable only after the deployed URL passes an external fetch test.
        if(traceFrames && (c=='G' || c=='U') && saveSettings){
            guideEnabled=c=='G';
            settings.putBool("guide",guideEnabled);
            Serial.printf("[GUIDE] enabled=%d\n",settings.getBool("guide",false));
        }
        if((c=='Y' || c=='V' || c=='Z' || c=='S') && traceFrames){replayProfile=c;replayStart=millis();replayShake=true;}
        if(traceFrames && (c=='x' || c=='W')){
            testAt=millis();
            if(c=='x')testTap=true;
            else testBlow=true;
            Serial.printf("[REPLAY] %c sceneMs=%lu\n",c,(unsigned long)(testAt-sceneStart));
        }
        if(c=='p' || c=='P'){
            traceFrames=c=='p';
            if(!traceFrames && !guideEnabled)guideMotion.clear();
            Serial.printf("[TRACE] %d\n",traceFrames);
        }
        if(c=='r')setView((orientation&4)|((orientation+1)&3));
        if(c=='m'){mirrorView();reportView();}
        if(c=='?'){
            reportView();
            Serial.printf("[GUIDE] enabled=%d entryMs=%lu opening=%d\n",
                guideEnabled,(unsigned long)GuideShake::entryMs,opening);
            Serial.printf("[TANK] active=%d ready=%d held=%d up=%.2f,%.2f,%.2f\n",
                aquarium,flip.ready,flip.held,flip.up[0],flip.up[1],flip.up[2]);
        }
        if(c=='v')setView(LCD_ROTATION);
        if(c=='k')toggleBgMode();
        if(c=='j' && aquarium)hd.world.nextReef((now-sceneStart)*.001f);
        if(c=='d'){opening=aquarium=false;diagnostics=true;}
        if(c=='q')toggleAquarium(now);
        if(c>='0' && c<='9')switchScene(c=='0'?9:c-'1',now,false);
        if(c=='t')switchScene(10,now,false);
        if(c=='f' || c=='s' || c=='h' || c=='w' || c=='c' || c=='b' || c=='z' || c=='d'){
            confirmedHit=pendingHit=Life::Hit{};
            impacts.pending=false;
            breath.queued=false;
            firstEdge=0;
        }
        if(c=='f')input=Tap;
        if(c=='s')input=DoubleTap;
        if(c=='h')input=Shake;
        if(c=='w')input=Blow;
        if(c=='c')input=ClapTwice;
        if(c=='b' && !aquarium && scene!=2 && scene!=10){
            bool fake=!hd.world.impostor;
            hd.world.reset(scene,(now-sceneStart)*.001f,fake);
        }
        if(c=='z'){if(aquarium)toggleAquarium(now);sleeping=!sleeping;lastHand=now;}
        if(c=='a'){autoCycle=!autoCycle;Serial.printf("AutoCycle=%d\n",autoCycle);}
    }
    // Ambient sound can look like two claps. Keep the tank open until a
    // deliberate flip, button press or serial command.
    if(aquarium && input==ClapTwice)input=Quiet;
    if(input!=Quiet){
        Serial.printf("[INPUT] gesture=%d pet=%s\n",int(input),SCENE_NAMES[scene]);
        sleeping=false;lastHand=now;
        if(input==ClapTwice){
            switchScene(scene+1,now);
            input=ClapTwice;
        }
    }
    float t=(now-sceneStart)*.001f;
    if(!diagnostics && !aquarium && autoCycle && !sleeping && now-lastSwitch>=30000 &&
       now-lastHand>=9000 && !holdMs && !guideMotion.moving && !impacts.pending && !(online && (flip.timing || flip.inverted)) &&
       !hd.world.busy(t) && !hd.world.evolved(t))
        switchScene(scene+1,now);
}

void setup() {
    Serial.begin(115200);
    Serial.setTxTimeoutMs(2);
    pinMode(9, INPUT_PULLUP);
    lcd.init();
    saveSettings = settings.begin("deskpet", false);
    guideEnabled=saveSettings && settings.getBool("guide",false);
    orientation = saveSettings ? (settings.getUChar("view", LCD_ROTATION) & 7) : LCD_ROTATION;
    showBg      = saveSettings ? settings.getBool("showBg", true) : true;
    savedTank=saveSettings?settings.getUChar("tankPet",0):0;
    if(savedTank>SCENE_COUNT)savedTank=0;
    lcd.setRotation(orientation);
    buffered = hd.begin(&lcd);
    if(buffered){
        if(!savedTank){
            hd.world.drawOpening(showBg);
            canvas->pushSprite(&lcd,0,0);
        }
        display.begin(lcd);
    }
    mic.begin();
    hd.world.seed=esp_random()|1;
    readings=xQueueCreate(36,sizeof(Motion));
    if(!readings || xTaskCreate(sensor::run,"imu",4096,nullptr,2,nullptr)!=pdPASS)
        status="TASK ERROR";
    lastPhysMs=millis();
    if(savedTank && buffered){
        scene=savedTank-1;
        toggleAquarium(lastPhysMs);
    }else{
        switchScene(0,lastPhysMs,false);
        opening=buffered;
    }
    // The loop must finish presenting each frame, even if the DMA worker
    // stalls. The platform watchdog also covers a blocked display sync.
    enableLoopWDT();
    startButton();
}

void loop(){
    mic.update();
    input=gestures();
    uint32_t now=millis();
    controls(now);
    if(buffered && saveSettings){
        uint8_t mode=aquarium ? uint8_t(scene+1) : 0;
        if(mode!=savedTank){
            if(settings.putUChar("tankPet",mode)==1)savedTank=mode;
            else{Serial.println("[MODE] save failed");saveSettings=false;}
        }
    }
    // Leave the first frame on the panel while the IMU learns gravity.
    // A deliberate interaction can start the normal scene immediately.
    if(opening){
        if(now-sceneStart<2000 && input==Quiet && !impacts.pending && !holdMs &&
           !guideMotion.moving && !sleeping && !inGuide && !traceFrames){
            delay(5);return;
        }
        opening=false;
    }
    if(inGuide){
        static bool canShake=false;
        if(guideDirty){
            display.sync();
            for(int i=0;i<7200;i++){
                uint8_t bits=guideBits[i];
                for(int k=0;k<8;k++)canvas->drawPixel((i%30)*8+k,i/30,
                    bits&(1<<k)?TFT_BLACK:TFT_WHITE);
            }
            canvas->pushSprite(&lcd,0,0);
            Serial.println("[GUIDE] LCD ready");
        }
        // Update only the two footer dots, outside the QR quiet zone.
        if(guideDirty || canShake!=!guideMotion.locked){
            guideDirty=false;
            canShake=!guideMotion.locked;
            for(int x:{13,226})lcd.fillCircle(x,230,4,canShake?TFT_DARKGREEN:TFT_ORANGE);
            Serial.printf("[GUIDE] ready=%d\n",canShake);
        }
        delay(5);return;
    }
    float dt=fminf(.09f,(now-lastPhysMs)*.001f);
    lastPhysMs=now;
    float follow=dt/(.12f+dt);
    float horizontal=online?flip.relative(0,accel[0]):0;
    float vertical=online?flip.relative(1,accel[1]):0;
    tilt+=follow*(constrain(horizontal,-1.f,1.f)-tilt);
    lift+=follow*(constrain(vertical,-1.f,1.f)-lift);
    gust+=follow*((mic.blowing?1.f:0.f)-gust);
    waterVel+=(24*(tilt-waterTilt)-3.8f*waterVel)*dt;
    waterTilt=constrain(waterTilt+waterVel*dt,-1.f,1.f);
    float t=(now-sceneStart)*.001f;
    uint32_t drawStart=micros();
    if(buffered){
        hd.world.pixels=static_cast<uint16_t*>(canvas->getBuffer());
        if(diagnostics)drawDiagnostics(*canvas);
        else{
            HdInput in{};
            in.first=confirmedHit;
            in.flipProgress=online?flip.progress():0;
            in.rearming=flip.held;
            if(impacts.pending && now-lastSwitch>=550 && impacts.impulse-lastSwitch>=550)
                in.pendingAge=(now-impacts.impulse)*.001f;
            in.t=t;in.input=input;in.tilt=tilt;in.lift=lift;in.gust=gust;
            in.sound=constrain((mic.level-.51f)*2.1f,0.f,1.f);
            in.beat=mic.beatPulse;in.waterTilt=waterTilt;
            in.sleeping=sleeping;in.showBg=showBg;
            in.transition=1-t/.42f;
            if(aquarium)hd.world.renderTank(in);
            else hd.world.render(scene,in);
        }
        if(guideMotion.progress()>440 && !diagnostics){
            hd.world.box(40,220,160,11,Habitat::ink,225);
            hd.world.box(44,223,int(152*guideMotion.progress()/GuideShake::entryMs),5,Habitat::aqua);
        }
        uint32_t held=holdMs;
        if(held>=350){
            auto& w=hd.world;
            auto color=held>=5000?w.rose:held>=2500?w.leaf:held>=900?w.aqua:w.honey;
            w.box(55,227,130,10,w.ink,220);
            w.box(60,230,held>=5000?120:int(held*120/5000),4,color);
            for(int mark:{22,60,120})w.box(59+mark,229,2,6,w.cream);
        }
        static uint32_t marked=0;
        int feedback=0;
        if(input!=Quiet && firstEdge && now-firstEdge<1000)feedback=int(input);
        else if(impacts.pending && firstEdge!=marked){marked=firstEdge;feedback=-1;}
        display.present(canvas,diagnostics?-1:aquarium?11+hd.world.reef:scene,
            micros()-drawStart,mic.blockCount(),flip.last,traceFrames,online,firstEdge,feedback,int(hd.world.act));
    }else drawDiagnostics(lcd);
    if(int32_t(now-reportAt)>=0){
        reportAt=now+650;
        Serial.printf("Pet=%s act=%d auto=%d cue=%d evo=%d form=%d imu=%02x retries=%lu heap=%u time=%lu\n",
            (diagnostics||!buffered)?"DIAG":aquarium?"Aquarium":SCENE_NAMES[scene],
            int(hd.world.act),hd.world.automatic,hd.world.showNotice(t)?int(hd.world.notice):0,hd.world.evolved(t),hd.world.form,
            online?who:0,(unsigned long)busRetries,ESP.getFreeHeap(),(unsigned long)now);
        Serial.printf("Accel %.2f %.2f %.2f checks=%lu rejected=%lu\n",accel[0],accel[1],accel[2],(unsigned long)countChecks,(unsigned long)countRejected);
        Serial.printf("[I2C] reads=%lu wire=%lu bad=%lu norm=%lu\n",
            (unsigned long)sensor::sampleCount,(unsigned long)sensor::wireErrors,(unsigned long)sensor::badBursts,(unsigned long)sensor::implausible);
        Serial.printf("[IMU] cycles=%lu failed=%lu overflow=%lu gaps=%lu\n",
            (unsigned long)sensor::cycles,(unsigned long)sensor::failed,
            (unsigned long)sensor::overflow,(unsigned long)sensor::gaps);
        Serial.printf("[HEALTH] reset=%d raw=%d frames=%lu busHz=%lu recovered=%lu maxGap=%lu windBlocked=%lu tankPet=%u\n",
            int(esp_reset_reason()),int(rtc_get_reset_reason(0)),(unsigned long)display.frames(),(unsigned long)sensor::busHz,
            (unsigned long)sensor::recovered,(unsigned long)sensor::maxGapMs,
            (unsigned long)tankBreath.rejected,savedTank);
        if(traceFrames)Serial.printf("[LCD] double=%d minHeap=%u stack=%u\n",display.parallel(),ESP.getMinFreeHeap(),
            (unsigned)uxTaskGetStackHighWaterMark(nullptr));
        if(traceFrames)Serial.printf("[SAMPLE] maxGapMs=%lu\n",(unsigned long)sensor::maxGapMs);
        if(aquarium)Serial.printf("[REEF] %d\n",hd.world.reef);
        else if(!diagnostics)Serial.printf("[NAME] %d\n",hd.world.shownName);
        mic.report();
    }
    delay(1);
}

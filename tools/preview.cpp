// WebAssembly preview uses the exact same 120x120 pixel renderer as the ESP32-C3 board.
#include "../firmware/include/world.h"
static uint16_t image[240 * 240];

extern "C" uint16_t* render(
    int scene, float seconds, float tilt, float lift, float sound, float beat,
    float gust, float waterTilt, float skill, float feed, float bonk,
    float slowAlert, float shellder, float headache, float gengarHide,
    float transition, int subForm, int dittoDisguise, int sleeping
) {
    PokeInput in{};
    in.t             = seconds;
    in.tilt          = tilt;
    in.lift          = lift;
    in.sound         = sound;
    in.beat          = beat;
    in.gust          = gust;
    in.waterTilt     = waterTilt;
    in.skill         = skill;
    in.feed          = feed;
    in.bonk          = bonk;
    in.slowAlert     = slowAlert;
    in.shellder      = shellder;
    in.headache      = headache;
    in.gengarHide    = gengarHide;
    in.transition    = transition;
    in.subForm       = subForm;
    in.dittoDisguise = (dittoDisguise != 0);
    in.sleeping      = (sleeping != 0);
    World w{image, in};
    w.paint(scene);
    return image;
}

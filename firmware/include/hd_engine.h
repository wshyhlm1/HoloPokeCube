#pragma once
#include <Arduino.h>
#include <LovyanGFX.hpp>
#include "habitat.h"

extern const uint32_t habitat_start[] asm("_binary_habitat_bin_start");
extern const uint32_t habitat_end[] asm("_binary_habitat_bin_end");

class HdPokemonEngine {
    lgfx::LGFX_Sprite frame;
public:
    Habitat world{nullptr,habitat_start};
    bool begin(lgfx::LGFX_Device*) {
        frame.setColorDepth(16);
        world.pixels=static_cast<uint16_t*>(frame.createSprite(240,240));
        return world.pixels && uintptr_t(habitat_end)-uintptr_t(habitat_start)==atlasBytes;
    }
    lgfx::LGFX_Sprite& frameBuffer(){return frame;}
};

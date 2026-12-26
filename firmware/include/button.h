#pragma once
#include <stdint.h>

// Sample independent of SPI drawing. Record duration at the first release
// edge, but require two stable samples before accepting a change.
struct BootButton {
    uint32_t edge=0, downAt=0;
    bool raw=false, down=false;
    uint32_t read(uint32_t ms,bool pressed){
        if(pressed!=raw){edge=ms;raw=pressed;}
        if(raw==down || ms-edge<10)return 0;
        down=raw;
        if(down){downAt=edge;return 0;}
        return edge-downAt>35?edge-downAt:0;
    }
};

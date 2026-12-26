#pragma once
#include <Arduino.h>
#include <LovyanGFX.hpp>

// One frame being scanned out and at most one being drawn. Never enqueue a
// third frame. A rotation change also waits for the last strip to finish.
class DisplayPipe {
    struct Job {
        const uint16_t* pixels;
        int scene;
        uint32_t drawUs, blocks, sampleMs;
        bool trace, online;
        uint32_t edge;
        int feedback,act;
    };
    QueueHandle_t jobs=nullptr;
    SemaphoreHandle_t idle=nullptr;
    lgfx::LGFX_Device* lcd=nullptr;
    lgfx::LGFX_Sprite second;
    lgfx::LGFX_Sprite* spare=&second;
    uint32_t previous=0;
    volatile uint32_t frameNumber=0;

    void send(const Job& job){
        uint32_t start=micros();
        lcd->startWrite();
        // A C3 SPI transaction is limited to 32768 bytes. Let the renderer
        // run during each 28800-byte transfer instead of busy-waiting.
        for(int y=0;y<240;y+=60){
            lcd->pushImageDMA(0,y,240,60,job.pixels+y*240);
            if(jobs)while(lcd->dmaBusy())delay(1);
            lcd->waitDMA();
        }
        lcd->endWrite();
        uint32_t done=micros();
        ++frameNumber;
        if(job.trace && previous){
            if(job.feedback)Serial.printf("[ACK] kind=%d act=%d ms=%lu #%lu\n",
                job.feedback,job.act,(unsigned long)(millis()-job.edge),(unsigned long)frameNumber);
            Serial.printf("[F] %d %lu %lu %lu %lu %lu #%lu\n",job.scene,
                (unsigned long)(done-previous),(unsigned long)job.drawUs,
                (unsigned long)(done-start),(unsigned long)job.blocks,
                (unsigned long)(job.online?millis()-job.sampleMs:UINT32_MAX),(unsigned long)frameNumber);
        }
        previous=done;
    }
    static void worker(void* arg){
        auto& self=*static_cast<DisplayPipe*>(arg);
        Job job;
        for(;;){
            xQueueReceive(self.jobs,&job,portMAX_DELAY);
            self.send(job);
            xSemaphoreGive(self.idle);
        }
    }
public:
    uint32_t frames()const{return frameNumber;}
    void begin(lgfx::LGFX_Device& device){
        lcd=&device;
        second.setColorDepth(16);
        if(!second.createSprite(240,240))return;
        jobs=xQueueCreate(1,sizeof(Job));
        idle=xSemaphoreCreateBinary();
        if(jobs && idle && xTaskCreate(worker,"lcd",4096,this,2,nullptr)==pdPASS){
            xSemaphoreGive(idle);
            return;
        }
        if(jobs)vQueueDelete(jobs);
        if(idle)vSemaphoreDelete(idle);
        second.deleteSprite();
        jobs=nullptr; idle=nullptr;
    }
    bool parallel()const{return jobs!=nullptr;}
    void sync(){
        if(!jobs)return;
        xSemaphoreTake(idle,portMAX_DELAY);
        xSemaphoreGive(idle);
    }
    void present(lgfx::LGFX_Sprite*& frame,int scene,uint32_t drawUs,uint32_t blocks,
                 uint32_t sampleMs,bool trace,bool online,uint32_t edge,int feedback,int act){
        Job job{static_cast<uint16_t*>(frame->getBuffer()),scene,drawUs,blocks,sampleMs,trace,online,
                edge,feedback,act};
        if(!jobs){send(job);return;}
        xSemaphoreTake(idle,portMAX_DELAY);
        xQueueSend(jobs,&job,portMAX_DELAY);
        auto* sent=frame;
        frame=spare;
        spare=sent;
    }
};

#pragma once
#include <Arduino.h>
#include "config.h"

HardwareSerial HoverSerial(2);

typedef struct __attribute__((packed)) {
   uint16_t start;
   int16_t  steer;
   int16_t  speed;
   uint16_t checksum;
} SerialCommand;

SerialCommand Command;

void HoverboardInit() {
    HoverSerial.begin(HOVER_BAUD_RATE, SERIAL_8N1, HOVER_RX_PIN, HOVER_TX_PIN);
}

void FlushHoverboard() {
    while (HoverSerial.available()) { 
        HoverSerial.read(); 
    }
}

void SendToHoverboard(int16_t speed, int16_t steer) {
    Command.start    = 0xABCD;
    Command.steer    = steer;
    Command.speed    = speed;
    Command.checksum = (uint16_t)(Command.start ^ (uint16_t)Command.steer ^ (uint16_t)Command.speed);
    
    HoverSerial.write((uint8_t *) &Command, sizeof(Command));
}
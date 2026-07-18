#pragma once
#include <Arduino.h>

// ---------------------------------------------------------
// HARDWARE CONTROLLER CONFIGURATION
// ---------------------------------------------------------
// 0 = DualSense (PS5), 1 = Nintendo Wiimote
#define ACTIVE_CONTROLLER 0 

// ---------------------------------------------------------
// HOVERBOARD SERIAL CONFIGURATION
// ---------------------------------------------------------
#define HOVER_BAUD_RATE 115200 
#define HOVER_RX_PIN 16 
#define HOVER_TX_PIN 14 

// ---------------------------------------------------------
// STARTUP CONSTANTS & TUNING
// ---------------------------------------------------------
#define MAX_SPEED 1000
#define ACCEL_RATE 5
#define DECEL_RATE 10                // Braking curve multiplier
#define REGEN_RATE 4                 // Coasting drag
#define DEADMAN_STOP_RATE 10         // Deadman curve multiplier
#define STEERING_DEADZONE 15         // Ignore tiny stick drifts
#define MINIMUM_SPEED 50             // Minimum speed motors will go, stops motors jittering or stalling at low speeds

// ---------------------------------------------------------
// DUALSENSE (PS5) HARDWARE BINDINGS & LED
// ---------------------------------------------------------
#define GET_PS5_DEADMAN()    (true) // Must be held to drive (true = always allow driving)
#define GET_PS5_THROTTLE()   (ps5.r2)
#define GET_PS5_BRAKE()      (ps5.l2)
#define GET_PS5_STEERING()   (ps5.lx)

// Solid LED Color to show connection (R, G, B) - 0 to 255
#define PS5_LED_R 0
#define PS5_LED_G 255
#define PS5_LED_B 0

// ---------------------------------------------------------
// WIIMOTE HARDWARE BINDINGS
// ---------------------------------------------------------
#define WII_BINDING_THROTTLE   0   // Index 0 = WII_BTN_TWO
#define WII_BINDING_BRAKE      1   // Index 1 = WII_BTN_ONE
#define WII_BINDING_DEADMAN    2   // Index 2 = WII_BTN_B

#define WII_USE_TILT           true // true = Wheel Tilt, false = D-Pad
#define WII_TILT_RANGE         25   // Max tilt sensitivity
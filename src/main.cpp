#include <Arduino.h>
#include <WiFi.h>
#include <ESP32Wiimote.h>
#include <ps5Controller.h>

#include "config.h" 
#include "hoverboard.h"

// WII RAW HARDWARE BITMASKS 
#define WII_BTN_TWO   0x0001
#define WII_BTN_ONE   0x0002
#define WII_BTN_B     0x0004
#define WII_BTN_A     0x0008
#define WII_BTN_MINUS 0x0010
#define WII_BTN_HOME  0x0080
#define WII_BTN_LEFT  0x0100
#define WII_BTN_RIGHT 0x0200
#define WII_BTN_DOWN  0x0400
#define WII_BTN_UP    0x0800
#define WII_BTN_PLUS  0x1000

ESP32Wiimote wiimote;

float current_speed = 0.0;     
int current_steering = 0;

int target_throttle = 0;
int target_brake = 0;
bool deadman_active = false;
bool ps5_led_initialized = false;

unsigned long last_physics_time = 0; 

// ---------------------------------------------------------
// HARDWARE MASK TRANSLATOR
// ---------------------------------------------------------
uint16_t getButtonMask(int binding_idx) {
    switch(binding_idx) {
        case 0: return WII_BTN_TWO;
        case 1: return WII_BTN_ONE;
        case 2: return WII_BTN_B;
        case 3: return WII_BTN_A;
        case 4: return WII_BTN_PLUS;
        case 5: return WII_BTN_MINUS;
        default: return WII_BTN_TWO;
    }
}

// ---------------------------------------------------------
// INPUT PROCESSING 
// ---------------------------------------------------------
void processInputs() {
    if (ACTIVE_CONTROLLER == 0) {
        // PS5 MODE
        if (ps5.isConnected()) {
            
            // Illuminate the LED on the first connection frame
            if (!ps5_led_initialized) {
                ps5.lightbar(PS5_LED_R, PS5_LED_G, PS5_LED_B);
                ps5.send();
                ps5_led_initialized = true;
            }

            deadman_active = GET_PS5_DEADMAN();

            target_throttle = map(constrain(GET_PS5_THROTTLE(), 0, 255), 0, 255, 0, 100);
            target_brake    = map(constrain(GET_PS5_BRAKE(), 0, 255), 0, 255, 0, 100);

            int stick_x = GET_PS5_STEERING();
            if (abs(stick_x) < STEERING_DEADZONE) current_steering = 0; 
            else current_steering = map(stick_x, -128, 127, -100, 100);
        } else {
            deadman_active = false; 
            ps5_led_initialized = false;
        }
    } else {
        // WIIMOTE MODE
        if (wiimote.available() > 0) {
            uint16_t buttons = (uint16_t)wiimote.getButtonState();
            
            deadman_active = ((buttons & getButtonMask(WII_BINDING_DEADMAN)) != 0);

            target_throttle = ((buttons & getButtonMask(WII_BINDING_THROTTLE)) != 0) ? 100 : 0;
            target_brake    = ((buttons & getButtonMask(WII_BINDING_BRAKE)) != 0) ? 100 : 0;

            if (WII_USE_TILT) {
                AccelState acc = wiimote.getAccelState();
                int tilt_delta = acc.yAxis - 128; 
                current_steering = constrain(map(tilt_delta, -WII_TILT_RANGE, WII_TILT_RANGE, -100, 100), -100, 100);
            } else {
                if ((buttons & WII_BTN_LEFT) != 0) current_steering = -100;
                else if ((buttons & WII_BTN_RIGHT) != 0) current_steering = 100;
                else current_steering = 0;
            }
        }
    }

    // DISCONNECT & DEADMAN FALLBACK OVERRIDE
    if (!deadman_active) {
        target_throttle = 0; 
        target_brake = 0; 
        current_steering = 0;
    }
}

// ---------------------------------------------------------
// KINEMATIC PHYSICS ENGINE
// ---------------------------------------------------------
// ---------------------------------------------------------
// KINEMATIC PHYSICS ENGINE (SPLIT DYNAMICS)
// ---------------------------------------------------------
// ---------------------------------------------------------
// KINEMATIC PHYSICS ENGINE (SPLIT DYNAMICS)
// ---------------------------------------------------------
void updateMotorPhysics() {
    bool is_accelerating = false;

    if (!deadman_active) {
        // 1. DEADMAN / EMERGENCY STOP (Mechanical / Linear Force)
        current_speed -= DEADMAN_STOP_RATE;
        
    } else if (target_brake > 0) {
        // 2. ACTIVE BRAKING (Mechanical / Linear Force)
        current_speed -= DECEL_RATE * (target_brake / 100.0);
        
    } else if (target_throttle > 0) {
        // 3. ACCELERATING
        float target_speed = (target_throttle / 100.0) * MAX_SPEED;
        
        if (target_speed > current_speed) {
            // Smooth acceleration curve
            current_speed += (target_speed - current_speed) * (ACCEL_RATE / 100.0);
            is_accelerating = true; // Flag that we are pushing the throttle
        } else {
            // If you partially let off the throttle, drag down to the new speed
            current_speed -= (current_speed - target_speed) * (REGEN_RATE / 1000.0);
        }
        
    } else {
        // 4. COASTING / REGEN (Drag / Exponential Decay)
        current_speed -= (current_speed * (REGEN_RATE / 1000.0));
    }

    // Apply the Minimum Speed clamp to stop creeping, 
    // BUT ONLY if we aren't actively trying to launch.
    if (!is_accelerating && current_speed < MINIMUM_SPEED) {
        current_speed = 0;
    }

    // Unconditional hard clamp to prevent the board from going in reverse 
    // from heavy linear braking
    if (current_speed < 0) {
        current_speed = 0;
    }
}

void setup() {
    Serial.begin(115200);
    
    WiFi.mode(WIFI_OFF);
    
    HoverboardInit(); 

    if (ACTIVE_CONTROLLER == 0) {
        ps5.begin();
    } else {
        wiimote.init(); 
    }

    Serial.println("Ready");
}

void loop() {
    if (ACTIVE_CONTROLLER == 1) {
        wiimote.task(); 
    }

    unsigned long current_time = millis();

    // 50Hz Hoverboard & Physics Loop
    if (current_time - last_physics_time >= 20) {
        last_physics_time = current_time;

        processInputs();
        updateMotorPhysics();
        SendToHoverboard((int16_t)current_speed, (int16_t)current_steering);
        
        // Debugging Output
        Serial.println("Speed: " + String((int)current_speed) + " | Steer: " + String(current_steering) + " | Throttle: " + String(target_throttle) + " | Brake: " + String(target_brake) + " | Deadman: " + (deadman_active ? "ON" : "OFF"));
    }
}
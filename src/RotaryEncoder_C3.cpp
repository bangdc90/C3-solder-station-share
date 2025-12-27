/**
 * @file RotaryEncoder_C3.cpp
 * @brief Rotary Encoder Library Implementation for ESP32-C3
 * 
 * @author Mr Vọc Sĩ
 * @copyright © 2025 Mr Vọc Sĩ. All Rights Reserved.
 * @license Educational Use Only - For commercial use, please contact the author.
 * @contact YouTube: https://www.youtube.com/@mrvocsi
 * 
 * This code is provided for educational purposes only.
 * Commercial use requires prior written permission from the author.
 */

#include "RotaryEncoder_C3.h"

RotaryEncoder_C3* RotaryEncoder_C3::instance = nullptr;

RotaryEncoder_C3::RotaryEncoder_C3() {
    state.position = 0;
    state.direction = ROTENC_NOT_SET;
    event_callback = nullptr;
    last_state = 0;
    debug_callback_fired = false;
    debug_clk_level = false;
    debug_dt_level = false;
    debug_last_direction = ROTENC_NOT_SET;
    instance = this;
}

bool RotaryEncoder_C3::init(uint8_t pin_clk, uint8_t pin_dta, uint32_t debounce_us) {
    _pin_clk = pin_clk;
    _pin_dta = pin_dta;
    this->debounce_us = debounce_us;
    
    pinMode(_pin_clk, INPUT_PULLUP);
    pinMode(_pin_dta, INPUT_PULLUP);
    delay(50);
    
    bool clkState = digitalRead(_pin_clk);
    bool dtState = digitalRead(_pin_dta);
    last_state = (clkState << 1) | dtState;
    
    state.position = 0;
    state.direction = ROTENC_NOT_SET;
    debug_callback_fired = false;
    
    detachInterrupt(digitalPinToInterrupt(_pin_clk));
    detachInterrupt(digitalPinToInterrupt(_pin_dta));
    
    attachInterrupt(digitalPinToInterrupt(_pin_clk), isrCommon, CHANGE);
    attachInterrupt(digitalPinToInterrupt(_pin_dta), isrCommon, CHANGE);
    
    Serial.println("Rotary encoder initialized with state table algorithm");
    Serial.print("Initial state - CLK: ");
    Serial.print(clkState);
    Serial.print(", DT: ");
    Serial.println(dtState);
    
    return true;
}

bool RotaryEncoder_C3::initButton(uint8_t pin, uint32_t debounce_us, rotenc_button_cb_t callback) {
    if (callback == nullptr) {
        return false;
    }
    
    button.pin = pin;
    button.debounce_us = debounce_us;
    button.callback = callback;
    button.cb_invoked = false;
    
    pinMode(button.pin, INPUT_PULLUP);
    attachInterrupt(digitalPinToInterrupt(button.pin), isrButton, CHANGE);
    
    Serial.println("Button interrupt initialized");
    
    return true;
}

void RotaryEncoder_C3::setEventCallback(rotenc_event_cb_t callback) {
    if (callback == nullptr) {
        Serial.println("CANH BAO: Dang dat callback thanh nullptr!");
    } else {
        Serial.println("Da dat callback ham encoderEventCallback thanh cong");
    }
    event_callback = callback;
}

void RotaryEncoder_C3::reset() {
    state.position = 0;
    state.direction = ROTENC_NOT_SET;
}

int32_t RotaryEncoder_C3::getPosition() {
    return state.position;
}

rotenc_direction_t RotaryEncoder_C3::getDirection() {
    return state.direction;
}

void IRAM_ATTR RotaryEncoder_C3::isrCommon() {
    if (instance) {
        static const int8_t STATE_TABLE[4][4] = {
            {  0,  1, -1,  2 },
            { -1,  0,  2,  1 },
            {  1,  2,  0, -1 },
            {  2, -1,  1,  0 }
        };
        
        bool clkState = digitalRead(instance->_pin_clk);
        bool dtState = digitalRead(instance->_pin_dta);
        uint8_t current = (clkState << 1) | dtState;
        
        instance->debug_clk_level = clkState;
        instance->debug_dt_level = dtState;
        
        int8_t dir = STATE_TABLE[instance->last_state][current];
        
        if (dir == 1) {
            instance->state.position++;
            instance->state.direction = ROTENC_CW;
            instance->debug_callback_fired = true;
            instance->debug_last_direction = ROTENC_CW;
            
            if (instance->event_callback != nullptr) {
                rotenc_event_t event;
                event.position = instance->state.position;
                event.direction = ROTENC_CW;
                instance->event_callback(event);
            }
        }
        else if (dir == -1) {
            instance->state.position--;
            instance->state.direction = ROTENC_CCW;
            instance->debug_callback_fired = true;
            instance->debug_last_direction = ROTENC_CCW;
            
            if (instance->event_callback != nullptr) {
                rotenc_event_t event;
                event.position = instance->state.position;
                event.direction = ROTENC_CCW;
                instance->event_callback(event);
            }
        }
        
        instance->last_state = current;
        delayMicroseconds(1000);
    }
}

void IRAM_ATTR RotaryEncoder_C3::isrButton() {
    if (instance) {
        detachInterrupt(digitalPinToInterrupt(instance->button.pin));
        instance->button.cb_invoked = true;
        delayMicroseconds(10000);
        
        if (instance->button.callback) {
            instance->button.callback(instance);
        }
        
        attachInterrupt(digitalPinToInterrupt(instance->button.pin), isrButton, CHANGE);
    }
}
void RotaryEncoder_C3::printDebugInfo() {
    bool clk_current = digitalRead(_pin_clk);
    bool dt_current = digitalRead(_pin_dta);
    uint8_t current_state = (clk_current << 1) | dt_current;
    
    Serial.print("Encoder State - CLK: ");
    Serial.print(clk_current ? "HIGH" : "LOW");
    Serial.print(", DT: ");
    Serial.print(dt_current ? "HIGH" : "LOW");
    Serial.print(", Current State: 0x");
    Serial.print(current_state, HEX);
    Serial.print(", Last State: 0x");
    Serial.print(last_state, HEX);
    Serial.print(", Position: ");
    Serial.print(state.position);
    Serial.print(", Direction: ");
    Serial.print(state.direction == ROTENC_CW ? "CW" : (state.direction == ROTENC_CCW ? "CCW" : "NONE"));
    Serial.print(", Events: ");
    Serial.println(debug_callback_fired ? "YES" : "NO");
    
    debug_callback_fired = false;
}

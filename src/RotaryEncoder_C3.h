/**
 * @file RotaryEncoder_C3.h
 * @brief Rotary Encoder Library for ESP32-C3
 * 
 * @author Mr Vọc Sĩ
 * @copyright © 2025 Mr Vọc Sĩ. All Rights Reserved.
 * @license Educational Use Only - For commercial use, please contact the author.
 * @contact YouTube: https://www.youtube.com/@mrvocsi
 * 
 * This code is provided for educational purposes only.
 * Commercial use requires prior written permission from the author.
 */

#ifndef ROTARY_ENCODER_C3_H
#define ROTARY_ENCODER_C3_H

#include <Arduino.h>

typedef enum {
    ROTENC_NOT_SET = 0,
    ROTENC_CW = 1,
    ROTENC_CCW = -1
} rotenc_direction_t;

typedef struct {
    int32_t position;
    rotenc_direction_t direction;
} rotenc_event_t;
typedef void (*rotenc_event_cb_t)(rotenc_event_t event);
typedef void (*rotenc_button_cb_t)(void *arg);

class RotaryEncoder_C3 {
public:
    RotaryEncoder_C3();
    bool init(uint8_t pin_clk, uint8_t pin_dta, uint32_t debounce_us = 5000);
    bool initButton(uint8_t pin, uint32_t debounce_us, rotenc_button_cb_t callback);
    void setEventCallback(rotenc_event_cb_t callback);
    void reset();
    int32_t getPosition();
    rotenc_direction_t getDirection();
    void printDebugInfo();

private:
    static void IRAM_ATTR isrButton();
    static void IRAM_ATTR isrCommon();
    uint8_t _pin_clk;
    uint8_t _pin_dta;
    
    // State
    struct {
        volatile int32_t position;
        volatile rotenc_direction_t direction;
    } state;
    
    // Button state
    struct {
        uint8_t pin;
        uint32_t debounce_us;
        rotenc_button_cb_t callback;
        volatile bool cb_invoked;
    } button;
    
    // Encoder state
    uint32_t debounce_us;
    
    // State machine for encoder
    volatile uint8_t last_state;
    
    // Debug variables
    volatile bool debug_callback_fired;
    volatile bool debug_clk_level;
    volatile bool debug_dt_level;
    volatile rotenc_direction_t debug_last_direction;
    rotenc_event_cb_t event_callback;
    
    // Static pointer to the instance (for ISR access)
    static RotaryEncoder_C3* instance;
};

#endif // ROTARY_ENCODER_C3_H

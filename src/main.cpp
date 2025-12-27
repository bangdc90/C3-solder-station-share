/**
 * @file main.cpp
 * @brief ESP32-C3 Soldering Station Control System
 * 
 * @author Mr Vọc Sĩ
 * @copyright © 2025 Mr Vọc Sĩ. All Rights Reserved.
 * @license Educational Use Only - For commercial use, please contact the author.
 * @contact YouTube: https://www.youtube.com/@mrvocsi
 * @video Tutorial: https://youtu.be/S8o4g12h2Ko
 * 
 * This code is provided for educational purposes only.
 * Commercial use requires prior written permission from the author.
 * 
 * Features:
 * - PID temperature control
 * - LVGL-based UI with real-time temperature graph
 * - Rotary encoder for setpoint adjustment
 * - INA3221 power monitoring
 * - Sleep mode support
 */

#include <Arduino.h>
#include <lvgl.h>
#include <LovyanGFX.hpp>
#include <Wire.h>
#include "SolderStationUI.h"
#include "RotaryEncoder_C3.h"
// Adafruit INA3221 library
#include <Adafruit_INA3221.h>
// For ESP32 light sleep
#include <esp_sleep.h>
// For persistent storage
#include <Preferences.h>

// Khai báo class LGFX cho màn hình
class LGFX : public lgfx::LGFX_Device {
private:
    lgfx::Panel_ST7789 _panel_instance;
    lgfx::Bus_SPI _bus_instance;
    lgfx::Light_PWM _light_instance;

public:
    LGFX(void) {
        // Cấu hình bus SPI
        {
          auto cfg = _bus_instance.config();
          cfg.spi_host = SPI2_HOST;
          cfg.spi_mode = 3;
          cfg.freq_write = 40000000;
          cfg.freq_read  = 16000000;
          cfg.spi_3wire  = true;
          cfg.use_lock   = true;
          cfg.dma_channel = SPI_DMA_CH_AUTO;
          cfg.pin_sclk = 4;
          cfg.pin_mosi = 6;
          cfg.pin_miso = -1;
          cfg.pin_dc   = 10;
          _bus_instance.config(cfg);
          _panel_instance.setBus(&_bus_instance);
        }

        // Cấu hình panel ST7789
        {
            auto cfg = _panel_instance.config();
            cfg.pin_cs = 20;
            cfg.pin_rst = 7;
            cfg.pin_busy = -1;
            cfg.panel_width = 172;
            cfg.panel_height = 320;
            cfg.offset_x = 34;
            cfg.offset_y = 0;
            cfg.offset_rotation = 3;
            cfg.dummy_read_pixel = 8;
            cfg.dummy_read_bits = 1;
            cfg.readable         = false;
            cfg.invert           = true;
            cfg.rgb_order        = false;  // Đổi thành false để thử BGR thay vì RGB
            cfg.dlen_16bit       = false;
            cfg.bus_shared       = true;
            
            _panel_instance.config(cfg);
        }

        // Khởi tạo màn hình
        setPanel(&_panel_instance);
    }
};

// Khai báo biến toàn cục
LGFX lcd;                 // Đối tượng màn hình
static lv_disp_draw_buf_t draw_buf;
static lv_color_t buf[172 * 10]; // Buffer cho LVGL (10 dòng của màn hình)
SolderStationUI ui;      // Đối tượng giao diện màn hình

// Biến mô phỏng cho việc hiển thị
float voltage = 20.7;
float current = 0.0;
float power = 0.0;
int temp1 = 300;
int temp2 = 350;
int temp3 = 400;
int currentTemp = 0;
int setTemp = 280;       // Giá trị nhiệt độ đặt

// Cấu hình cho Rotary Encoder với thư viện chuyên dụng cho ESP32-C3
const int ROTARY_PIN_A = 5;  // Pin A (CLK) 
const int ROTARY_PIN_B = 21;  // Pin B (DT)
RotaryEncoder_C3 encoder;     // Đối tượng encoder
int encoderValue = 280;       // Giá trị hiện tại của encoder
int lastEncoderValue = 280;   // Giá trị trước đó của encoder
int encoderStep = 5;          // Mỗi bước tăng/giảm 5 độ để điều khiển mịn hơn

// Button and LED pins
const int BUTTON_PIN = 2;     // Pin for control button (with pull-up)
const int LED_PIN = 3;        // Pin for status LED

// PWM control pin for soldering iron
const int PWM_PIN = 1;        // Pin for PWM output to control heating element

// System state variables
volatile bool systemActive = true;   // System active state (volatile as changed in ISR)
volatile bool buttonPressed = false; // Flag for button press detection
unsigned long lastButtonTime = 0;    // For button debounce

// PWM configuration for 16V GOOT soldering iron
// Frequency: 20kHz is optimal for ferrite transformers in soldering irons
// It's above audible range but low enough for good switching efficiency
const int PWM_FREQUENCY = 20000;  // 20kHz - optimal for soldering iron control
const int PWM_RESOLUTION = 10;    // 10-bit resolution (0-1023)
const int PWM_CHANNEL = 0;        // LEDC channel 0

// PID Controller parameters
struct PIDController {
    float kp;           // Proportional gain
    float ki;           // Integral gain  
    float kd;           // Derivative gain
    float setpoint;     // Target temperature
    float integral;     // Integral accumulator
    float lastError;    // Previous error for derivative
    float lastInput;    // Previous input for derivative on measurement
    unsigned long lastTime; // Last calculation time
    float outputMin;    // Minimum output limit
    float outputMax;    // Maximum output limit
    bool useDerivativeOnMeasurement; // Use derivative on measurement instead of error
};

// PID instance - Enhanced responsiveness tuning
PIDController pid = {
    .kp = 9.0f,         // Increase P for faster response (7.0 → 9.0)
    .ki = 0.7f,         // Increase Ki for quicker steady-state correction (0.5 → 0.7)
    .kd = 1.8f,         // Increase D to handle faster response without overshoot (1.5 → 1.8)
    .setpoint = 350.0f, // Default setpoint
    .integral = 0.0f,
    .lastError = 0.0f,
    .lastInput = 0.0f,
    .lastTime = 0,
    .outputMin = 0.0f,
    .outputMax = 1023.0f, // Max PWM value
    .useDerivativeOnMeasurement = true // Better for noisy temperature readings
};

// Adafruit INA3221 object
Adafruit_INA3221 ina3221;

// Preferences object for persistent storage
Preferences preferences;

// INA3221 I2C
#define INA3221_ADDR 0x40
#define INA3221_SHUNT_REG_CH1 0x01
#define INA3221_SHUNT_LSB_V 0.0001294f // 40uV per bit

// helper to read signed 16-bit register from INA3221
int16_t ina3221_read_reg16(uint8_t reg) {
    Wire.beginTransmission(INA3221_ADDR);
    Wire.write(reg);
    if (Wire.endTransmission(false) != 0) {
        return 0x8000; // error sentinel
    }
    Wire.requestFrom(INA3221_ADDR, (uint8_t)2);
    if (Wire.available() < 2) return 0x8000;
    uint8_t hi = Wire.read();
    uint8_t lo = Wire.read();
    int16_t val = (int16_t)((hi << 8) | lo);
    return val;
}

// Bộ đếm thời gian để cập nhật dữ liệu
uint32_t lastUpdateTime = 0;
uint32_t graphUpdateTime = 0;
uint32_t tempUpdateTime = 0;

// Global virtual encoder value
static int virtualEncoderValue = 280;

// Function to sync virtual encoder with actual value
void syncVirtualEncoder(int actualValue) {
    virtualEncoderValue = actualValue;
    Serial.print("Virtual encoder synced to: ");
    Serial.println(actualValue);
}

// Hàm callback cho sự kiện encoder với giới hạn đồng bộ
void encoderEventCallback(rotenc_event_t event) {
    // Determine direction based on position change
    static int lastPosition = 0;
    int direction = 0;
    if (event.position > lastPosition) {
        direction = 1;  // Clockwise
    } else if (event.position < lastPosition) {
        direction = -1; // Counter-clockwise
    }
    lastPosition = event.position;
    
    // Update virtual value based on direction, respecting limits
    if (direction != 0) {
        int newVirtualValue = virtualEncoderValue + (direction * encoderStep);
        
        // Apply limits to virtual value
        if (newVirtualValue >= 100 && newVirtualValue <= 450) {
            virtualEncoderValue = newVirtualValue;
        }
        // If at limit (100 or 450), don't change virtualValue
        // This prevents dead zone - next opposite direction will immediately respond
    }
    
    encoderValue = virtualEncoderValue;
    
    // Debug encoder behavior
    static int lastDebugValue = 0;
    if (encoderValue != lastDebugValue) {
        lastDebugValue = encoderValue;
        Serial.print("ENC: hw_pos="); Serial.print(event.position);
        Serial.print(", dir="); Serial.print(direction);
        Serial.print(", virtual="); Serial.println(virtualEncoderValue);
    }
}

// Hàm flush cho LVGL (cần thiết cho driver)
void my_disp_flush(lv_disp_drv_t *disp, const lv_area_t *area, lv_color_t *color_p) {
    uint32_t w = (area->x2 - area->x1 + 1);
    uint32_t h = (area->y2 - area->y1 + 1);

    lcd.startWrite();    
    lcd.setAddrWindow(area->x1, area->y1, w, h);
    
    // Sử dụng trực tiếp writePixels với con trỏ đúng kiểu dữ liệu
    lcd.writePixels((lgfx::rgb565_t *)&color_p->full, w * h);
    
    lcd.endWrite();

    lv_disp_flush_ready(disp);
}

// --- Ultra-fast filtering for minimal lag ---
// Reduce median window to absolute minimum for speed
#define MEDIAN_WINDOW 3  // Keep 3 for spike removal but optimize implementation
float median_buf[MEDIAN_WINDOW] = {0};
int median_idx = 0;

// Exponential moving average (EMA) - optimized for minimal lag
float ema_value = NAN; // start undefined so first sample seeds it
const float EMA_ALPHA = 0.65f; // Aggressive for fast tracking, reduce filter lag (0.45 → 0.65)

// Variables for temperature control
float filteredTemp = 0.0f;    // Current filtered temperature
float rawTemp = 0.0f;         // Current raw temperature
int pwmOutput = 0;            // Current PWM output value

// Temperature control deadband to prevent chattering
const float TEMP_DEADBAND = 1.0f; // ±1°C deadband around setpoint

// Temperature prediction for overshoot prevention
float predictedTemp = 0.0f;   // Predicted temperature based on rate of change
float lastTempForPrediction = 0.0f;
int savedSetTemp = 280; // Variable to hold saved setTemp

// Save setTemp to flash memory
void saveSetTemp(int temp) {
    if(savedSetTemp != temp) { // Only save if changed
        savedSetTemp = temp;
        preferences.begin("solder", false);
        preferences.putInt("setTemp", temp);
        preferences.end();
        Serial.print("Saved setTemp: ");
        Serial.println(temp);
    }
}

// Load setTemp from flash memory
int loadSetTemp() {
    preferences.begin("solder", true); // read-only
    int temp = preferences.getInt("setTemp", 250); // default 250°C
    savedSetTemp = temp;
    preferences.end();
    Serial.print("Loaded setTemp: ");
    Serial.println(temp);
    return temp;
}

// Ultra-fast median filter optimized for 3 samples
float median_filter(float sample) {
    median_buf[median_idx] = sample;
    median_idx = (median_idx + 1) % MEDIAN_WINDOW;

    // Optimized 3-element median without array copy
    float a = median_buf[0];
    float b = median_buf[1];  
    float c = median_buf[2];
    
    // Fast 3-element median using min/max operations
    if (a > b) {
        if (b > c) return b;           // a > b > c
        else if (a > c) return c;      // a > c > b  
        else return a;                 // c > a > b
    } else {
        if (a > c) return a;           // b > a > c
        else if (b > c) return c;      // b > c > a
        else return b;                 // c > b > a
    }
}

// Apply EMA, seed on first valid sample
float ema_filter(float sample) {
    if (isnan(ema_value)) {
        ema_value = sample;
    } else {
        ema_value = EMA_ALPHA * sample + (1.0f - EMA_ALPHA) * ema_value;
    }
    return ema_value;
}

// Initialize PWM for heater control
void initPWM() {
    // Configure LEDC
    ledcSetup(PWM_CHANNEL, PWM_FREQUENCY, PWM_RESOLUTION);
    ledcAttachPin(PWM_PIN, PWM_CHANNEL);
    
    // Start with 0% duty cycle (heater off)
    ledcWrite(PWM_CHANNEL, 0);
    
    Serial.print("PWM initialized on pin ");
    Serial.print(PWM_PIN);
    Serial.print(" at ");
    Serial.print(PWM_FREQUENCY);
    Serial.println("Hz");
}

// Set PWM output with rate limiting to prevent sudden changes
void setPWMOutput(int value) {
    // Clamp value to valid range
    if (value < 0) value = 0;
    if (value > 1023) value = 1023;
    
    // Rate limiting: limit how fast PWM can change
    static int lastPWM = 0;
    const int MAX_PWM_CHANGE = 100; // Increased to allow faster power changes (about 10% of full scale)
    
    int change = value - lastPWM;
    if (change > MAX_PWM_CHANGE) {
        value = lastPWM + MAX_PWM_CHANGE;
    } else if (change < -MAX_PWM_CHANGE) {
        value = lastPWM - MAX_PWM_CHANGE;
    }
    
    lastPWM = value;
    ledcWrite(PWM_CHANNEL, value);
}

// BASELINE PID - Step 1: Simple P-only control for characterization
float calculatePID(PIDController* controller, float input) {
    unsigned long now = millis();
    float timeChange = (float)(now - controller->lastTime);
    
    // Only calculate if enough time has passed (minimum 10ms for stability)
    if (timeChange < 10) {
        return controller->integral; // Return last output
    }
    
    // Calculate error
    float error = controller->setpoint - input;
    
    // STEP 1: Pure P control - no adaptive zones, no prediction
    float pTerm = controller->kp * error;
    
    // STEP 1: I and D terms disabled for baseline
    float iTerm = 0.0f;
    float dTerm = 0.0f;
    
    // Convert timeChange from ms to seconds for future I/D calculation
    float timeChangeSec = timeChange / 1000.0f;
    
    if (controller->ki > 0.0f) {
        // Integral term (will be enabled in Step 2)
        controller->integral += error * timeChangeSec;
        
        // Simple integral windup protection - increase limit for better I term
        float integralLimit = 300.0f;
        if (controller->integral > integralLimit) controller->integral = integralLimit;
        if (controller->integral < -integralLimit) controller->integral = -integralLimit;
        
        iTerm = controller->ki * controller->integral;
    }
    
    if (controller->kd > 0.0f) {
        // Derivative term (will be enabled in Step 3)
        if (controller->useDerivativeOnMeasurement) {
            dTerm = -controller->kd * (input - controller->lastInput) / timeChangeSec;
            controller->lastInput = input;
        } else {
            dTerm = controller->kd * (error - controller->lastError) / timeChangeSec;
            controller->lastError = error;
        }
    }
    
    // Calculate total output - no prediction for baseline
    float output = pTerm + iTerm + dTerm;
    
    // Apply output limits
    if (output > controller->outputMax) output = controller->outputMax;
    if (output < controller->outputMin) output = controller->outputMin;
    
    // Save values for next calculation
    controller->lastTime = now;
    
    // Enhanced debug output for tuning
    static unsigned long lastDebugTime = 0;
    if (now - lastDebugTime > 1000) { // Debug every 1 second
        lastDebugTime = now;
        Serial.print("PID_OPTIMIZED: SP="); Serial.print(controller->setpoint, 1);
        Serial.print(" PV="); Serial.print(input, 1);
        Serial.print(" Error="); Serial.print(error, 1);
        Serial.print(" P="); Serial.print(pTerm, 1);
        Serial.print(" I="); Serial.print(iTerm, 1);
        Serial.print(" I_acc="); Serial.print(controller->integral, 1);
        Serial.print(" D="); Serial.print(dTerm, 1);
        Serial.print(" OUT="); Serial.print(output, 1);
        Serial.print(" ("); Serial.print((output*100)/1023, 1); Serial.println("%)");
    }
    
    return output;
}

// Polling-based button debounce (avoids using attachInterrupt which conflicts with encoder)
void pollButton() {
    static unsigned long lastDebounceTime = 0;
    static int lastButtonState = HIGH; // input pull-up: HIGH when not pressed
    int reading = digitalRead(BUTTON_PIN);

    if (reading != lastButtonState) {
        // reset the debounce timer
        lastDebounceTime = millis();
    }

    if ((millis() - lastDebounceTime) > 50) { // 50ms debounce
        // if the button state has been stable for longer than debounce
        static int stableState = HIGH;
        if (reading != stableState) {
            stableState = reading;
            // Button pressed (active low)
            if (stableState == LOW) {
                buttonPressed = true;
            }
        }
    }

    lastButtonState = reading;
}

// Update measurement data using Adafruit INA3221 library (reads CH2)
// Note: Adafruit INA3221 channels are 1..3. We read channel 2 per your wiring.
void updateMeasurementData() {
    // Skip if system is not active
    if (!systemActive) return;
    
    const float R_SHUNT = 0.05f; // R050

    int ch = 1; // channel index (0..2)
    float v_shunt = ina3221.getShuntVoltage(ch);
    float bus_V = ina3221.getBusVoltage(ch);

    // If library returns NAN on error, handle it
    if (isnan(v_shunt) || isnan(bus_V)) {
        Serial.println("INA3221 library read error on CH2");
        ui.updateVoltage(0);
        ui.updateCurrent(0);
        ui.updatePower(0);
        return;
    }

    float currentA = v_shunt / R_SHUNT;

    float powerW = bus_V * currentA;
    
    // Store these values so we can refresh UI when waking up
    voltage = bus_V;
    current = currentA;
    power = powerW;

    ui.updateVoltage(bus_V);
    ui.updateCurrent(currentA);
    ui.updatePower(powerW);

    // Serial.print("INA3221 lib CH2: BusV="); Serial.print(bus_V, 3);
    // Serial.print(" V, I="); Serial.print(currentA, 3);
    // Serial.print(" A, P="); Serial.print(powerW, 3);
    // Serial.println(" W");
}

// Hàm đọc và xử lý rotary encoder
void updateEncoderValue() {
    // Only update if system is active
    if (!systemActive) return;
    
    // Kiểm tra xem giá trị encoder có thay đổi không
    if (encoderValue != lastEncoderValue) {
        // Cập nhật nhiệt độ và UI
        setTemp = encoderValue;
        ui.updateSetTemp(setTemp);
        
        // Debug chi tiết hơn để theo dõi
        Serial.print("UI Update - Encoder Value: ");
        Serial.print(encoderValue);
        Serial.print(", Previous Value: ");
        Serial.print(lastEncoderValue);
        Serial.print(", Direction: ");
        Serial.print(encoderValue > lastEncoderValue ? "CW/Increasing" : "CCW/Decreasing");
        Serial.print(", Set Temp: ");
        Serial.println(setTemp);
        
        // Cập nhật giá trị cuối
        lastEncoderValue = encoderValue;
    }
}

// Wake up the system
void wakeSystem() {
    // Update system state
    systemActive = true;
    
    // Reset PID to prevent integral windup from sleep period
    pid.integral = 0.0f;
    pid.lastTime = millis();
    
    // Turn on LED
    digitalWrite(LED_PIN, LOW);
    digitalWrite(0, HIGH);
    
    // Wake up display
    lcd.wakeup(); // Wake display from sleep mode
    lcd.setBrightness(255); // Full brightness
    
    Serial.println("System woke up, PID reset");
}

// Put system to sleep
void sleepSystem() {
    // Update system state
    systemActive = false;
    
    // Turn off PWM heater control (SAFETY CRITICAL)
    setPWMOutput(0);
    Serial.println("PWM heater turned OFF for sleep mode");
    
    // Turn off LED
    digitalWrite(LED_PIN, HIGH);
    
    digitalWrite(0, LOW);
    // Turn off display
    lcd.setBrightness(0); // Set brightness to zero
    lcd.sleep(); // Put display to sleep
    
    Serial.println("System in sleep mode");
}

// Handle button press to toggle system state
void handleButtonPress() {
    if (buttonPressed) {
        // Toggle system state
        if (systemActive) {
            sleepSystem();
        } else {
            wakeSystem();
        }
        
        buttonPressed = false;
    }
}

// Temperature control function - runs PID and updates PWM
void updateTemperatureControl() {
    // Update PID setpoint from encoder
    pid.setpoint = (float)setTemp;
    
    // Calculate PID output
    float pidOutput = calculatePID(&pid, filteredTemp);
    
    // Convert to PWM value (0-1023)
    pwmOutput = (int)(pidOutput + 0.5f);
    
    // Set PWM output
    setPWMOutput(pwmOutput);
}

// New function: read INA3221 CH1 shunt voltage and convert to temperature
void updateTemperature_new() {
    // Skip if system is not active
    if (!systemActive) return;
    
    // DEBUG: Start timing measurement
    unsigned long startTime = micros();
    
    // Read signed 16-bit shunt register for CH1
    unsigned long i2cStartTime = micros();
    int16_t raw = ina3221_read_reg16(INA3221_SHUNT_REG_CH1);
    unsigned long i2cTime = micros() - i2cStartTime;
    
    if (raw == 0x8000) {
        Serial.println("INA3221: I2C read error");
        ui.updateCurrentTemp(0);
        return;
    }

    // Convert to volts: LSB = 40uV
    unsigned long convStartTime = micros();
    float v_shunt = raw * INA3221_SHUNT_LSB_V; // volts
    float mv = v_shunt * 1000.0f; // millivolts
    unsigned long convTime = micros() - convStartTime;
    
    // Store raw temperature for analysis
    rawTemp = mv;
    
    // Apply optimized filtering for PID control
    unsigned long filterStartTime = micros();
    float med = median_filter(mv);
    unsigned long medianTime = micros() - filterStartTime;
    
    unsigned long emaStartTime = micros();
    float smooth = ema_filter(med);
    unsigned long emaTime = micros() - emaStartTime;
    
    unsigned long totalFilterTime = micros() - filterStartTime;
    
    // Store filtered temperature for PID
    filteredTemp = smooth;

    // Smart display logic to hide oscillations around setpoint
    if (smooth < 0) smooth = 0;
    int newCurrentTemp = (int)(smooth + 0.5f);
    
    // Static variables for display logic
    static int displayedTemp = 0;
    static int lastSetTemp = setTemp;
    static bool isAtSetpoint = false;
    static unsigned long setpointReachedTime = 0;
    
    // Check if setTemp changed - reset display logic
    if (setTemp != lastSetTemp) {
        lastSetTemp = setTemp;
        isAtSetpoint = false;
        displayedTemp = newCurrentTemp; // Immediately start updating
        ui.updateCurrentTemp(displayedTemp);
        Serial.println("SetTemp changed - Display updating enabled");
    }
    // Check if we've reached setpoint (within ±2°C tolerance)
    else if (!isAtSetpoint && abs(newCurrentTemp - setTemp) <= 2) {
        isAtSetpoint = true;
        setpointReachedTime = millis();
        displayedTemp = setTemp; // Lock display to setpoint
        ui.updateCurrentTemp(displayedTemp);
        Serial.print("Setpoint reached - Display locked at ");
        Serial.println(setTemp);
    }
    // If not at setpoint, keep updating display
    else if (!isAtSetpoint) {
        displayedTemp = newCurrentTemp;
        ui.updateCurrentTemp(displayedTemp);
    }
    // If at setpoint but temperature drops significantly, re-enable updating
    else if (isAtSetpoint && (newCurrentTemp < setTemp - 10)) {
        isAtSetpoint = false;
        displayedTemp = newCurrentTemp;
        ui.updateCurrentTemp(displayedTemp);
        Serial.println("Temp dropped significantly - Display updating re-enabled");
    }
    
    // Update currentTemp for internal use (logging, etc.)
    currentTemp = newCurrentTemp;
    
    // Graph always shows real temperature for debugging
    int graphValue = map(currentTemp, 0, 500, 0, 480);
    ui.addGraphPoint(graphValue);

    // Run temperature control
    unsigned long pidStartTime = micros();
    updateTemperatureControl();
    unsigned long pidTime = micros() - pidStartTime;
    
    // Calculate total processing time
    unsigned long totalTime = micros() - startTime;

    // Debug output with timing analysis
    static unsigned long lastTempDebug = 0;
    static unsigned long lastTimingDebug = 0;
    unsigned long now = millis();
    
    // Temperature debug every 2 seconds
    if (now - lastTempDebug > 2000) {
        lastTempDebug = now;
        Serial.print("Temp: Raw="); Serial.print(rawTemp, 1);
        Serial.print("°C, Actual="); Serial.print(currentTemp);
        Serial.print("°C, Display="); Serial.print(displayedTemp);
        Serial.print("°C, Set="); Serial.print(setTemp);
        Serial.print("°C, PWM="); Serial.print(pwmOutput);
        Serial.print("/1023 ("); Serial.print((pwmOutput*100)/1023); 
        Serial.print("%), AtSP="); Serial.print(isAtSetpoint ? "YES" : "NO");
        Serial.println();
    }
}

void setup() {
    Serial.begin(115200);
    delay(1000);
    Serial.println("Khởi động");
    
    // Initialize button with pull-up (polling will be used instead of interrupt)
    pinMode(BUTTON_PIN, INPUT_PULLUP);
    pinMode(0, OUTPUT);
    digitalWrite(0, HIGH);

    // Initialize LED
    pinMode(LED_PIN, OUTPUT);
    digitalWrite(LED_PIN, systemActive ? LOW : HIGH); // LED reflects system state
    
    Serial.println("Button and LED initialized");
    
    // Initialize PWM for heater control
    initPWM();
    
    // Initialize PID controller
    pid.lastTime = millis();
    pid.integral = 0.0f;
    pid.lastInput = 0.0f;
    Serial.println("PID controller initialized");
    
    // Khởi tạo Wire cho INA3221 (SDA=8, SCL=9)
    Wire.begin(8, 9);
    Serial.println("Wire đã được khởi tạo cho INA3221");

    // Initialize INA3221 via Adafruit library
    if (ina3221.begin()) {
        Serial.println("INA3221 init OK");
    } else {
        Serial.println("INA3221 init failed");
    }

    // Khởi tạo màn hình
    lcd.init();
    
    // Đặt màu nền
    lcd.setColorDepth(16);
    lcd.fillScreen(TFT_BLACK);
    
    Serial.println("Màn hình đã khởi tạo");
    
    // Khởi tạo LVGL
    lv_init();
    
    // Khởi tạo buffer cho LVGL
    lv_disp_draw_buf_init(&draw_buf, buf, NULL, 172 * 10);
    
    // Đăng ký driver màn hình cho LVGL
    static lv_disp_drv_t disp_drv;
    lv_disp_drv_init(&disp_drv);
    disp_drv.hor_res = 320;  // Chiều ngang sau khi xoay = 320
    disp_drv.ver_res = 172;  // Chiều dọc sau khi xoay = 172
    disp_drv.flush_cb = my_disp_flush;
    disp_drv.draw_buf = &draw_buf;
    lv_disp_drv_register(&disp_drv);
    
    Serial.println("LVGL đã khởi tạo");
    
    // Khởi tạo giao diện Solder Station
    ui.init();
    
    // Cập nhật giá trị ban đầu
    ui.updateVoltage(voltage);
    ui.updateCurrent(current);
    ui.updatePower(power);

    
    // Cấu hình rotary encoder với thư viện chuyên dụng cho ESP32-C3
    // Khởi tạo encoder với debounce 1000us (1ms) để cải thiện độ tin cậy
    if (encoder.init(ROTARY_PIN_A, ROTARY_PIN_B, 1000)) {
        // Thiết lập callback để nhận sự kiện
        encoder.setEventCallback(encoderEventCallback);
        
        // Khởi tạo encoder với giá trị ban đầu
        encoder.reset();
        
        // Kiểm tra callback có được đặt đúng không
        Serial.println("Callback đã được đặt, đang đợi sự kiện encoder...");
    } else {
        Serial.println("Lỗi khởi tạo encoder");
    }
    
    // Load saved setTemp from flash
    setTemp = loadSetTemp();
    
    // Đặt giá trị ban đầu từ saved setTemp và sync virtual encoder
    encoderValue = setTemp;
    lastEncoderValue = encoderValue;
    syncVirtualEncoder(setTemp); // Sync virtual encoder to loaded value
    
    // Delay nhỏ để đảm bảo các chân được ổn định
    delay(50);
    
    // Khởi tạo giá trị nhiệt độ đặt
    ui.updateSetTemp(setTemp);
    
    Serial.println("Rotary Encoder đã khởi tạo với thư viện chuyên dụng cho ESP32-C3");
    
    // Đọc nhiệt độ ban đầu
    updateTemperature_new();
    
    Serial.println("UI đã tạo xong");
}

void loop() {
    // Các biến thời gian để quản lý non-blocking
    uint32_t now = millis();
    
    // Poll the button (non-interrupt) and handle presses
    pollButton();
    handleButtonPress();
    
    // Only process system functions if active
    if (systemActive) 
    {
        // Cập nhật LVGL
        lv_timer_handler();
        
        // Xử lý encoder (encoder đã được cập nhật trong ngắt)
        updateEncoderValue();
        saveSetTemp(setTemp);
        
        // Temperature reading and control - optimized for I2C bottleneck
        // 100ms to compensate for 1.2ms processing time (120ms → 100ms)
        if (now - tempUpdateTime >= 100) {
            tempUpdateTime = now;
            updateTemperature_new();
        }
        
        // Update measurement data less frequently (500ms is fine for display)
        if (now - lastUpdateTime > 500) {
            lastUpdateTime = now;
            updateMeasurementData();
        }
    } else {
        setPWMOutput(0);
        pwmOutput = 0;
    }
    
    // Không sử dụng delay cố định để tăng tốc độ xử lý
    // Cho phép CPU xử lý các công việc khác
    yield();
}
/**
 * @file SolderStationUI.h
 * @brief Solder Station User Interface Library for LVGL
 * 
 * @author Mr Vọc Sĩ
 * @copyright © 2025 Mr Vọc Sĩ. All Rights Reserved.
 * @license Educational Use Only - For commercial use, please contact the author.
 * @contact YouTube: https://www.youtube.com/@mrvocsi
 * 
 * This code is provided for educational purposes only.
 * Commercial use requires prior written permission from the author.
 */

#ifndef SOLDER_STATION_UI_H
#define SOLDER_STATION_UI_H

#include <lvgl.h>

static const lv_color_t COLOR_TITLE      = { .full = 0xBDF7 };
static const lv_color_t COLOR_VOLTAGE    = { .full = 0x055E }; 
static const lv_color_t COLOR_CURRENT    = { .full = 0xFF47 }; // Màu dòng điện
static const lv_color_t COLOR_POWER      = { .full = 0xF400 }; // Màu công suất
static const lv_color_t COLOR_TEMP1      = { .full = 0x4D6A }; // Màu nhiệt độ 1
static const lv_color_t COLOR_TEMP2      = { .full = 0xBDF7 }; // Màu nhiệt độ 2
static const lv_color_t COLOR_TEMP3      = { .full = 0xBDF7 }; // Màu nhiệt độ 3
static const lv_color_t COLOR_CURRENT_TEMP = { .full = 0xF800 }; // Màu nhiệt độ hiện tại (đỏ)
static const lv_color_t COLOR_SET_TEMP   = { .full = 0x4D6A }; // Màu nhiệt độ cài đặt
static const lv_color_t COLOR_GRID       = { .full = 0xBDF7 }; // Màu lưới đồ thị
static const lv_color_t COLOR_WHITE      = { .full = 0xFFFF };

#define SCREEN_WIDTH     172
#define SCREEN_HEIGHT    320
#define MAX_GRAPH_POINTS 240

class SolderStationUI {
public:
    SolderStationUI();
    void init();
    void updateVoltage(float value);
    void updateCurrent(float value);
    void updatePower(float value);
    void updateTemp1(int value);
    void updateTemp2(int value);
    void updateTemp3(int value);
    void updateCurrentTemp(int value);
    void updateSetTemp(int value);
    void addGraphPoint(int value);
    void updateGraph();
    
    enum TempSensor { TEMP1, TEMP2, TEMP3 };
    void selectSetTempSource(TempSensor sensor);
    
private:
    void createLayout();
    void createStatusBar();
    void createTemperatureInfo();
    void createGraph();
    
    lv_obj_t* _screen;
    lv_obj_t* _labelVoltage;
    lv_obj_t* _labelCurrent;
    lv_obj_t* _labelPower;
    lv_obj_t* _labelTemp1;
    lv_obj_t* _labelTemp2;
    lv_obj_t* _labelTemp3;
    lv_obj_t* _labelCurrentTemp;
    lv_obj_t* _labelSetTemp;
    lv_obj_t* _labelSet;
    lv_obj_t* _chart;
    lv_chart_series_t* _tempSeries;
    TempSensor _currentTempSource;
};

#endif // SOLDER_STATION_UI_H

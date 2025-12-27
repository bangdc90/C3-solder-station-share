/**
 * @file SolderStationUI.cpp
 * @brief Solder Station User Interface Implementation
 * 
 * @author Mr Vọc Sĩ
 * @copyright © 2025 Mr Vọc Sĩ. All Rights Reserved.
 * @license Educational Use Only - For commercial use, please contact the author.
 * @contact YouTube: https://www.youtube.com/@mrvocsi
 * 
 * This code is provided for educational purposes only.
 * Commercial use requires prior written permission from the author.
 */

#include <stdio.h>
#include "SolderStationUI.h"

SolderStationUI::SolderStationUI() {
    _currentTempSource = TEMP1;
}

void SolderStationUI::init() {
    _screen = lv_obj_create(NULL);
    lv_obj_set_style_bg_color(_screen, lv_color_black(), 0);
    lv_disp_load_scr(_screen);
    
    createLayout();
    createStatusBar();
    createTemperatureInfo();
    createGraph();
}
void SolderStationUI::createLayout() {
    lv_obj_t* hline2 = lv_line_create(_screen);
    static lv_point_t hline2_points[] = {{5, 54}, {315, 54}};
    lv_line_set_points(hline2, hline2_points, 2);
    lv_obj_set_style_line_color(hline2, COLOR_GRID, 0);
    lv_obj_set_style_line_width(hline2, 1, 0);
}
void SolderStationUI::createStatusBar() {
    const int box_w = 47;
    const int box_h = 50;
    const int box_gap = 3;
    const int start_x = 12;
    const int title_h = 14;

    lv_color_t blue = lv_color_hex(0x1EB7FF);
    lv_color_t blue2 = lv_color_hex(0x00A5D6);
    lv_color_t dark_bg = lv_color_black();
    lv_color_t set_yellow = lv_color_hex(0xFFD54F);

    const char* titles[4] = { "VOLT", "AMP", "POW", "SET" };
    for (int i = 0; i < 4; ++i) {
        int x = start_x + i * (box_w + box_gap);
        // Outer container
        lv_obj_t* outer = lv_obj_create(_screen);
        lv_obj_set_size(outer, box_w, box_h);
        lv_obj_set_pos(outer, x, 2);
        lv_obj_set_style_radius(outer, 5, 0);
        lv_obj_set_style_bg_color(outer, (i == 3) ? set_yellow : blue, 0);
        // remove border for clean filled box
        lv_obj_set_style_border_width(outer, 0, 0);
        // (no border color needed)
        lv_obj_set_style_pad_all(outer, 0, 0);

        // Title label at top center of outer
        lv_obj_t* t = lv_label_create(outer);
        lv_obj_set_style_text_color(t, lv_color_black(), 0);
        lv_obj_set_style_text_font(t, &lv_font_montserrat_14, 0);
        lv_label_set_text(t, titles[i]);
        lv_obj_align(t, LV_ALIGN_TOP_MID, 0, 2);

        // Inner black rounded rect (child of outer)
        lv_obj_t* inner = lv_obj_create(outer);
        lv_obj_set_size(inner, box_w - 4, box_h - 26);
        lv_obj_set_pos(inner, 2, 18);
        lv_obj_set_style_bg_color(inner, dark_bg, 0);
        // remove inner border for clean look
        lv_obj_set_style_border_width(inner, 0, 0);
        lv_obj_set_style_radius(inner, 3, 0);
        // (no border color needed)
        lv_obj_set_style_pad_all(inner, 0, 0);

        // Value label (centered in inner)
        lv_obj_t* v = lv_label_create(inner);
        lv_obj_set_style_text_color(v, lv_color_white(), 0);
        lv_obj_set_style_text_font(v, &lv_font_montserrat_16, 0);
        lv_label_set_text(v, (i == 0) ? "20.7" : (i == 3 ? "300" : "0.00"));
        lv_obj_center(v);

        // Store references for updates
        if (i == 0) {
            _labelVoltage = v; // volts
        } else if (i == 1) {
            _labelCurrent = v; // amps
        } else if (i == 2) {
            _labelPower = v; // power
        } else if (i == 3) {
            _labelSetTemp = v; // set value (we'll format with unit when updating)
            // add a small label for the 'SET' title already created; remove old _labelSet
            _labelSet = t; // reuse
        }
    }
}

// Tạo phần hiển thị thông tin nhiệt độ
void SolderStationUI::createTemperatureInfo() {
    // Nhiệt độ hiện tại (large)
    _labelCurrentTemp = lv_label_create(_screen);
    lv_obj_set_style_text_color(_labelCurrentTemp, COLOR_CURRENT_TEMP, 0);
    #if LV_FONT_MONTSERRAT_36
    lv_obj_set_style_text_font(_labelCurrentTemp, &lv_font_montserrat_44, 0);
    #endif
    lv_label_set_text(_labelCurrentTemp, "000");
    lv_obj_set_pos(_labelCurrentTemp, 215, 4);
}

// Tạo đồ thị
void SolderStationUI::createGraph() {
    // Tạo biểu đồ
    _chart = lv_chart_create(_screen);
    lv_obj_set_size(_chart, 266, 105);
    lv_obj_set_pos(_chart, 13, 59);
    
    // Thiết lập các thuộc tính cơ bản
    lv_obj_set_style_bg_opa(_chart, 0, 0); // Làm cho chart trong suốt
    lv_obj_set_style_border_width(_chart, 1, 0); // Đặt viền bề rộng 1px
    lv_obj_set_style_border_color(_chart, lv_color_hex(0xBDF7), 0); // Màu viền giống màu lưới
    lv_obj_set_style_border_side(_chart, LV_BORDER_SIDE_RIGHT | LV_BORDER_SIDE_BOTTOM, 0); // Chỉ hiển thị viền phải và dưới
    lv_obj_set_style_pad_all(_chart, 0, 0); // Loại bỏ padding
    lv_obj_set_style_radius(_chart, 0, 0); // Loại bỏ bo góc
    
    // Thiết lập loại biểu đồ và số điểm dữ liệu
    lv_chart_set_type(_chart, LV_CHART_TYPE_LINE);
    lv_chart_set_point_count(_chart, MAX_GRAPH_POINTS);
    lv_chart_set_range(_chart, LV_CHART_AXIS_PRIMARY_Y, 0, 480);
    
    // Thiết lập kích thước các điểm dữ liệu
    lv_obj_set_style_size(_chart, 2, LV_PART_INDICATOR);
    
    // Cấu hình các đường lưới
    lv_chart_set_div_line_count(_chart, 5, 12); // 5 đường ngang (4 khoảng), 12 đường dọc (11 khoảng)
    
    // Thiết lập màu cho các đường lưới (0xBDF7)
    lv_obj_set_style_line_color(_chart, lv_color_hex(0xBDF7), LV_PART_MAIN);
    
    // Kích hoạt hiển thị trục Y với các tick marks
    // major_len: độ dài của tick lớn, minor_len: độ dài tick nhỏ
    // major_cnt: số lượng tick lớn giữa các label, draw_size: kích thước vùng vẽ nhãn
    lv_chart_set_axis_tick(_chart, LV_CHART_AXIS_PRIMARY_Y, 10, 5, 5, 1, true, 50);
    
    // Thiết lập màu và font cho nhãn trục
    lv_obj_set_style_text_color(_chart, COLOR_WHITE, LV_PART_TICKS);
    #if LV_FONT_MONTSERRAT_12
    lv_obj_set_style_text_font(_chart, &lv_font_montserrat_12, LV_PART_TICKS);
    #endif
    
    // Tạo nhãn nhiệt độ ở trục Y với vị trí tương ứng với các đường lưới
    // Tính toán vị trí dựa trên kích thước chart và số lượng chia
    int chart_height = 105;
    int y_labels_count = 5; // Số lượng nhãn (tương ứng với 5 đường ngang)
    int y_segment_height = chart_height / (y_labels_count - 1);
    int y_top = 59; // Vị trí y của đỉnh chart
    int x_right = 13 + 266 + 5; // Vị trí x của nhãn (bên phải chart + padding)
    
    // Tạo các nhãn với giá trị từ 0 đến 480, bước 120
    for (int i = 0; i < y_labels_count; i++) {
        int value = 480 - i * (480 / (y_labels_count - 1)); // Giá trị từ cao đến thấp (480, 360, 240, 120, 0)
        int y_pos = y_top + i * y_segment_height - 6; // -6 để căn giữa với đường lưới
        
        lv_obj_t* label = lv_label_create(_screen);
        lv_obj_set_style_text_color(label, COLOR_WHITE, 0);
        #if LV_FONT_MONTSERRAT_12
        lv_obj_set_style_text_font(label, &lv_font_montserrat_12, 0);
        #endif
        
        char buffer[8];
        snprintf(buffer, sizeof(buffer), "%d", value);
        lv_label_set_text(label, buffer);
        lv_obj_set_pos(label, x_right, y_pos);
    }
    
    // Thêm series cho nhiệt độ
    _tempSeries = lv_chart_add_series(_chart, lv_color_white(), LV_CHART_AXIS_PRIMARY_Y);
    
    // Khởi tạo với các giá trị mẫu
    for (uint16_t i = 0; i < MAX_GRAPH_POINTS; i++) {
        lv_chart_set_next_value(_chart, _tempSeries, 0);
    }
}

// Cập nhật các giá trị
void SolderStationUI::updateVoltage(float value) {
    char buffer[16];
    snprintf(buffer, sizeof(buffer), "%.1f", value);
    lv_label_set_text(_labelVoltage, buffer);
}

void SolderStationUI::updateCurrent(float value) {
    char buffer[16];
    snprintf(buffer, sizeof(buffer), "%.2f", value);
    lv_label_set_text(_labelCurrent, buffer);
}

void SolderStationUI::updatePower(float value) {
    char buffer[16];
    snprintf(buffer, sizeof(buffer), "%.2f", value);
    lv_label_set_text(_labelPower, buffer);
}

void SolderStationUI::updateCurrentTemp(int value) {
    char buffer[16];
    snprintf(buffer, sizeof(buffer), "%d°", value);
    lv_label_set_text(_labelCurrentTemp, buffer);
    // addGraphPoint(value);
}

void SolderStationUI::updateSetTemp(int value) {
    char buffer[16];
    snprintf(buffer, sizeof(buffer), "%d°", value);
    lv_label_set_text(_labelSetTemp, buffer);
}

// Thêm điểm vào đồ thị
void SolderStationUI::addGraphPoint(int value) {
    lv_chart_set_next_value(_chart, _tempSeries, value);
    lv_chart_refresh(_chart);
}

// Cập nhật đồ thị
void SolderStationUI::updateGraph() {
    lv_chart_refresh(_chart);
}

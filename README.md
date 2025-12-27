# ESP32-C3 Soldering Station 🛠️

[![YouTube Channel](https://img.shields.io/badge/YouTube-Mr%20Vọc%20Sĩ-red?style=flat&logo=youtube)](https://www.youtube.com/@mrvocsi)
[![Video Tutorial](https://img.shields.io/badge/Video-Tutorial-blue?style=flat&logo=youtube)](https://youtu.be/S8o4g12h2Ko)
[![License](https://img.shields.io/badge/License-Educational%20Use%20Only-green?style=flat)](#license)

## 📝 Giới thiệu / Introduction

Dự án trạm hàn nhiệt độ điều khiển bằng ESP32-C3 với giao diện đồ họa LVGL, kiểm soát nhiệt độ PID chính xác, và màn hình hiển thị thời gian thực.

ESP32-C3 based soldering station with LVGL graphical interface, precise PID temperature control, and real-time display.

## ✨ Tính năng / Features

- ⚡ **Điều khiển nhiệt độ PID chính xác** - Precise PID temperature control
- 📊 **Giao diện đồ họa LVGL** với biểu đồ nhiệt độ thời gian thực - LVGL GUI with real-time temperature graph  
- 🎛️ **Rotary Encoder** để điều chỉnh nhiệt độ đặt - Rotary encoder for setpoint adjustment
- 🔋 **Giám sát năng lượng INA3221** - INA3221 power monitoring (voltage, current, power)
- 💤 **Chế độ ngủ** tiết kiệm năng lượng - Power-saving sleep mode
- 🌡️ **Dải nhiệt độ**: 100°C - 450°C - Temperature range: 100°C - 450°C
- 📺 **Màn hình ST7789** 172x320 pixels - ST7789 display 172x320 pixels
- ⚙️ **Tần số PWM**: 20kHz (tối ưu cho đầu hàn) - PWM frequency: 20kHz (optimized for soldering iron)

## 🔧 Phần cứng / Hardware

### Linh kiện chính / Main Components

- **MCU**: ESP32-C3 (RISC-V single-core, 160MHz)
- **Display**: ST7789 TFT LCD 172x320 pixels (SPI)
- **Power Monitor**: INA3221 (I2C, 3-channel current/voltage sensor)
- **Encoder**: Rotary encoder (KY-040 compatible)
- **Soldering Iron**: 16V GOOT or compatible heating element

### Sơ đồ kết nối / Pin Configuration

| Component | ESP32-C3 Pin | Description |
|-----------|-------------|-------------|
| **Display ST7789** | | |
| SCLK | GPIO 4 | SPI Clock |
| MOSI | GPIO 6 | SPI Data |
| DC | GPIO 10 | Data/Command |
| CS | GPIO 20 | Chip Select |
| RST | GPIO 7 | Reset |
| **INA3221** | | |
| SDA | GPIO 8 | I2C Data |
| SCL | GPIO 9 | I2C Clock |
| **Rotary Encoder** | | |
| CLK | GPIO 5 | Clock signal |
| DT | GPIO 21 | Data signal |
| SW | GPIO 2 | Button (optional) |
| **Control** | | |
| PWM Out | GPIO 1 | Heater control |
| Status LED | GPIO 3 | System status |
| Power On | GPIO 0 | Power indicator |

## 📦 Cài đặt / Installation

### 1. Yêu cầu / Requirements

- [PlatformIO](https://platformio.org/) (recommended) or Arduino IDE
- ESP32 board package
- Required libraries (auto-installed by PlatformIO):
  - LVGL 8.x
  - LovyanGFX
  - Adafruit INA3221
  - ESP32 Arduino Core

### 2. Clone dự án / Clone the project

```bash
git clone https://github.com/yourusername/C3_solder_station.git
cd C3_solder_station
```

### 3. Build và Upload / Build and Upload

#### Với PlatformIO / With PlatformIO:

```bash
pio run --target upload
```

#### Với Arduino IDE / With Arduino IDE:

1. Mở `src/main.cpp` trong Arduino IDE
2. Cài đặt các thư viện cần thiết thông qua Library Manager
3. Chọn board "ESP32C3 Dev Module"
4. Chọn cổng COM phù hợp
5. Nhấn Upload

## 🎮 Sử dụng / Usage

1. **Khởi động** - Bật nguồn, màn hình sẽ hiển thị giao diện chính
2. **Điều chỉnh nhiệt độ** - Xoay rotary encoder để tăng/giảm nhiệt độ đặt (bước nhảy 5°C)
3. **Theo dõi** - Quan sát nhiệt độ hiện tại, điện áp, dòng điện và công suất trên màn hình
4. **Chế độ ngủ** - Nhấn nút (nếu có) để vào/thoát chế độ ngủ

### Controls:

- **Rotary Encoder**: Xoay để điều chỉnh nhiệt độ đặt / Rotate to adjust setpoint temperature
- **Button**: Vào/Thoát chế độ ngủ / Enter/Exit sleep mode

## 📊 Thông số PID / PID Parameters

Các thông số PID đã được tối ưu cho đầu hàn 16V GOOT:

```cpp
Kp = 9.0   // Proportional gain
Ki = 0.7   // Integral gain
Kd = 1.8   // Derivative gain
```

Bạn có thể điều chỉnh trong file `main.cpp` nếu cần tùy chỉnh cho đầu hàn khác.

## 📹 Video hướng dẫn / Video Tutorial

Xem video hướng dẫn chi tiết trên YouTube:

[![Video Tutorial](https://img.youtube.com/vi/S8o4g12h2Ko/maxresdefault.jpg)](https://youtu.be/S8o4g12h2Ko)

🔗 **Link**: https://youtu.be/S8o4g12h2Ko

Kênh YouTube: **[@mrvocsi](https://www.youtube.com/@mrvocsi)**

## 📁 Cấu trúc dự án / Project Structure

```
C3_solder_station/
├── include/
│   ├── SolderStationUI.h    # UI header file
│   └── lv_conf.h             # LVGL configuration
├── src/
│   ├── main.cpp              # Main application
│   ├── RotaryEncoder_C3.cpp  # Rotary encoder driver
│   ├── RotaryEncoder_C3.h    # Rotary encoder header
│   ├── SolderStationUI.cpp   # UI implementation
├── lib/                      # Additional libraries
├── platformio.ini            # PlatformIO configuration
└── README.md                 # This file
```

## 🔒 License

**© 2025 Mr Vọc Sĩ. All Rights Reserved.**

### Điều khoản sử dụng / Terms of Use:

- ✅ **Sử dụng cho mục đích học tập** - FREE for educational purposes
- ✅ **Sử dụng cá nhân** - FREE for personal use
- ✅ **Nghiên cứu và phát triển** - FREE for research and development
- ❌ **Sử dụng thương mại** - Commercial use requires written permission

### Commercial Use:

Nếu bạn muốn sử dụng mã nguồn này cho mục đích thương mại, vui lòng liên hệ tác giả.

If you want to use this code for commercial purposes, please contact the author.

### Liên hệ / Contact:

- 📧 Email: Contact via YouTube channel
- 📺 YouTube: [@mrvocsi](https://www.youtube.com/@mrvocsi)
- 💬 Comment: Leave a message on the [tutorial video](https://youtu.be/S8o4g12h2Ko)

## 🤝 Đóng góp / Contributing

Mọi đóng góp đều được hoan nghênh! Nếu bạn muốn cải thiện dự án:

1. Fork dự án này
2. Tạo branch mới (`git checkout -b feature/AmazingFeature`)
3. Commit thay đổi (`git commit -m 'Add some AmazingFeature'`)
4. Push lên branch (`git push origin feature/AmazingFeature`)
5. Tạo Pull Request

## ⚠️ Disclaimer / Tuyên bố từ chối trách nhiệm

- Dự án này được cung cấp "nguyên trạng" không có bảo hành
- Tác giả không chịu trách nhiệm về bất kỳ thiệt hại nào
- Sử dụng với trách nhiệm và cẩn thận khi làm việc với nhiệt độ cao

This project is provided "as is" without warranty of any kind. The author is not responsible for any damages. Use with caution when working with high temperatures.

## 📚 Tài liệu tham khảo / References

- [ESP32-C3 Documentation](https://docs.espressif.com/projects/esp-idf/en/latest/esp32c3/)
- [LVGL Documentation](https://docs.lvgl.io/)
- [LovyanGFX Library](https://github.com/lovyan03/LovyanGFX)
- [INA3221 Datasheet](https://www.ti.com/product/INA3221)

---

**Made with ❤️ by Mr Vọc Sĩ**

⭐ Nếu dự án hữu ích, đừng quên để lại star! / If you find this project helpful, please give it a star!

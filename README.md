# Arduino Air Purifier with DSM501A Dust Sensor

A smart air purifier system built with Arduino that automatically controls fan speed based on air quality using a PID algorithm. Features a 4-block MAX7219 LED matrix display with animated icons and ambient light sensing.

## 🚀 Features

### Core Functionality
- **Real-time Air Quality Monitoring**: DSM501A dust sensor provides continuous AQI readings
- **PID Control Algorithm**: Automatically adjusts fan speed based on air quality
- **Smart Display System**: 4-block MAX7219 LED matrix with animated icons
- **Ambient Light Sensing**: LDR automatically adjusts display brightness
- **Multiple Control Modes**: Auto, manual low, and high speed settings

### Display Features
- **4-Block LED Matrix**: Shows AQI and fan speed simultaneously
- **Animated Icons**: 
  - Rotating fan animation
  - Pulsing AQI indicator
- **Startup Animation**: "Hi Manoj" scrolling welcome message
- **Adaptive Brightness**: Auto-adjusts based on ambient light

### User Interface
- **Dual Button Control**: 
  - Brightness control (Auto/Off/Low/High)
  - Fan speed control (Auto/Low/High)
- **Real-time Feedback**: Live AQI and fan speed percentage display
- **Visual Status Indicators**: Clear labels and numerical values
- **Mode Display Feedback**: 2-second mode confirmation display when buttons are pressed

## 🔧 Hardware Requirements

### Components
- **Arduino Board** (Uno, Nano, or compatible)
- **DSM501A Dust Sensor** - Air quality monitoring
- **MAX7219 4-Block LED Matrix Display** - Visual output
- **LDR (Light Dependent Resistor)** - Ambient light sensing
- **2x Push Buttons** - User interface control
- **PWM Fan** - Air purification (12V DC fan recommended)
- **Breadboard & Jumper Wires** - Circuit connections
- **Power Supply** - 12V for fan, 5V for Arduino

### Optional Components
- **Fan Driver Circuit** - MOSFET/Transistor for high-power fans
- **Enclosure** - Project housing
- **Air Filter** - HEPA or activated carbon filter

## 📋 Pin Connections

| Component | Arduino Pin | Description |
|-----------|-------------|-------------|
| DSM501A Dust Sensor | Pin 2 | Digital input for dust detection |
| Fan PWM Control | Pin 9 | PWM output for fan speed control |
| LDR (Light Sensor) | A0 | Analog input for ambient light |
| Brightness Button | Pin 3 | Input with internal pull-up |
| Fan Control Button | Pin 4 | Input with internal pull-up |
| MAX7219 DIN | Pin 11 | Data input for LED matrix |
| MAX7219 CLK | Pin 13 | Clock signal for LED matrix |
| MAX7219 CS | Pin 10 | Chip select for LED matrix |

## 📦 Required Libraries

Install these libraries through Arduino IDE Library Manager:

```bash
# Required Libraries
- LedControl.h (for MAX7219 displays)
- PID_v1.h (for PID control algorithm)
```

## 🛠️ Installation & Setup

### 1. Hardware Assembly
1. Connect all components according to the pin diagram above
2. Ensure proper power supply for both Arduino (5V) and fan (12V)
3. Mount the DSM501A sensor in an accessible location for air sampling
4. Position the LDR to receive ambient light

### 2. Software Setup
1. Install required libraries in Arduino IDE
2. Open `air_purifier.ino` in Arduino IDE
3. Select your Arduino board and port
4. Upload the code to your Arduino

### 3. Calibration (Optional)
- Adjust PID parameters (`Kp`, `Ki`, `Kd`) in the code for optimal performance
- Modify brightness thresholds based on your environment
- Fine-tune AQI calculation if needed

## 🎮 Usage Instructions

### Power On
1. Connect power supply
2. System displays startup animation
3. "Hi Manoj" message scrolls across display
4. System enters normal operation mode

### Display Information
- **First 2 blocks**: Show AQI (Air Quality Index) value
- **Last 2 blocks**: Show fan speed percentage
- **Animated icons**: Provide visual status feedback
- **Mode confirmation**: Shows selected mode for 2 seconds when buttons are pressed

### Button Controls

#### Brightness Button (Pin 3)
- **Press once**: Auto brightness (based on ambient light) - displays "BRIGHT AUTO"
- **Press twice**: Display off - displays "BRIGHT OFF"
- **Press three times**: Low brightness - displays "BRIGHT LOW"
- **Press four times**: High brightness - displays "BRIGHT HIGH"
- **Press again**: Cycle back to auto

#### Fan Control Button (Pin 4)
- **Press once**: Auto mode (PID-controlled based on AQI) - displays "FAN AUTO"
- **Press twice**: Low speed (33% power) - displays "FAN LOW"
- **Press three times**: High speed (100% power) - displays "FAN HIGH"
- **Press again**: Cycle back to auto

## 🔬 Technical Details

### AQI Calculation
The system converts dust concentration to Air Quality Index:
- **0-50**: Good (Green)
- **51-100**: Moderate (Yellow)
- **101-150**: Unhealthy for Sensitive Groups (Orange)
- **151-200**: Unhealthy (Red)
- **201-300**: Very Unhealthy (Purple)
- **301-500**: Hazardous (Maroon)

### PID Control Algorithm
- **Setpoint**: 50 (target AQI)
- **Kp**: 2.0 (Proportional gain)
- **Ki**: 0.5 (Integral gain)
- **Kd**: 0.1 (Derivative gain)
- **Output Range**: 0-255 (PWM values)

### Display Brightness Levels
- **Auto**: 2-15 (based on LDR reading)
- **Off**: 0
- **Low**: 2
- **High**: 15

### Mode Display System
- **Duration**: 2 seconds (2000ms)
- **Brightness Mode Display**: Shows "BRIGHT" + current mode (AUTO/OFF/LOW/HIGH)
- **Fan Mode Display**: Shows "FAN" + current mode (AUTO/LOW/HIGH)
- **Automatic Return**: Returns to normal AQI/fan speed display after 2 seconds
- **Visual Feedback**: Clear text confirmation of selected modes

## 🔧 Troubleshooting

### Common Issues

#### Display Not Working
- Check MAX7219 connections (DIN, CLK, CS)
- Verify power supply to LED matrix
- Ensure library is properly installed

#### Fan Not Responding
- Check PWM pin connection (Pin 9)
- Verify fan power supply (12V)
- Test fan directly with power supply

#### Sensor Readings Inaccurate
- Clean DSM501A sensor lens
- Ensure proper air flow to sensor
- Check sensor positioning

#### Buttons Not Responding
- Verify button connections and pull-up resistors
- Check for loose connections
- Test buttons with multimeter

### Performance Optimization
- Adjust PID parameters for your specific environment
- Modify brightness thresholds based on lighting conditions
- Fine-tune AQI calculation for your location
- Customize mode display duration if needed (currently 2 seconds)

## 📊 System Specifications

- **Operating Voltage**: 5V (Arduino) + 12V (Fan)
- **Current Draw**: ~500mA (Arduino) + Fan current
- **Display Resolution**: 32x8 pixels (4x 8x8 blocks)
- **Sensor Accuracy**: ±10% (DSM501A)
- **Response Time**: <30 seconds for AQI updates
- **Mode Display Time**: 2 seconds for button feedback
- **Operating Temperature**: 0-50°C

## 🤝 Contributing

Feel free to contribute improvements:
1. Fork the project
2. Create a feature branch
3. Make your changes
4. Submit a pull request

## 📄 License

This project is open source and available under the MIT License.

## 👨‍💻 Author

Created by Manoj - Arduino Air Purifier Project

---

**Note**: This system is designed for educational and personal use. For commercial applications, ensure compliance with local regulations and safety standards. 
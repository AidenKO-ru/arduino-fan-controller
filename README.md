# Arduino Fan Controller

Arduino and Wemos D1 Mini fan speed control with thermistor temperature sensor and PWM MOSFET control.

## Features

- **Thermistor-based temperature sensing** using Steinhart-Hart equation for accuracy
- **PWM fan speed control** via N-Channel MOSFET
- **Linear temperature mapping** from TEMP_MIN to TEMP_MAX
- **Serial monitoring** for debugging and data logging
- **Two implementations:**
  - `fan_controller.ino` - Arduino Uno/Nano (5V, 8-bit PWM)
  - `fan_controller_wemos.ino` - Wemos D1 Mini (3.3V, 10-bit PWM, ESP8266)

## Hardware Requirements

### Components
- NTC 10K Thermistor
- 10K Ohm resistor (voltage divider)
- N-Channel MOSFET (IRF540N or similar)
- 1K Ohm resistor (gate protection)
- 10µF capacitor (optional, for smoothing)
- DC fan (12V recommended)

### Pin Connections

#### Arduino Version
- **A0**: Thermistor analog input (voltage divider output)
- **D9**: MOSFET gate (PWM control)
- **GND**: Common ground
- **5V**: Reference voltage

#### Wemos D1 Mini Version
- **A0**: Thermistor analog input (voltage divider output)
- **D8** (GPIO15): MOSFET gate (PWM control)
- **GND**: Common ground
- **3V3**: Reference voltage

### Circuit Diagram

```
Thermistor Voltage Divider:
        3.3V/5V
         |
         [10K resistor]
         |
    +----+----+
    |         |
   GND    [Thermistor]
            |
            +---> A0 (ADC input)

MOSFET Control:
    Arduino D9 (or Wemos D8) --[1K]--+
                                     |
                                   Gate
                                     |
                              Source---+---GND
                                     |
                                   Drain
                                     |
                                   Fan
                                     |
                                   12V
```

## Configuration

Edit these constants to customize behavior:

```cpp
const float TEMP_MIN = 20.0;  // Fan starts at 20°C
const float TEMP_MAX = 50.0;  // Full speed at 50°C
const int PWM_MIN = 50;       // Minimum PWM value
const int PWM_MAX = 255;      // Maximum PWM value (255 for Arduino, 1023 for Wemos)
```

### Thermistor Calibration

Update the Steinhart-Hart coefficients (A, B, C) based on your thermistor datasheet:

```cpp
const float A = 1.009249522e-03;
const float B = 2.378405444e-04;
const float C = 2.019202697e-07;
```

## Serial Output

The code sends data to Serial at:
- **Arduino**: 9600 baud
- **Wemos**: 115200 baud

Example output:
```
Raw ADC: 512 | Temp: 25.50°C | PWM: 150 (58.82%)
```

## Features

### Optional Smoothing
Enable the smoothing function for noisy sensor readings:

```cpp
// Uncomment and use getSmoothedReading() instead of analogRead()
int getSmoothedReading();
```

### Optional WiFi Interface (Wemos Only)
Uncomment the WiFi section to enable web-based monitoring:

```cpp
// Update SSID and password
const char* ssid = "YOUR_SSID";
const char* password = "YOUR_PASSWORD";
```

## Temperature Control Logic

- **Below TEMP_MIN**: Fan OFF (PWM = 0)
- **TEMP_MIN to TEMP_MAX**: Linear increase in fan speed
- **Above TEMP_MAX**: Fan FULL SPEED

## License

MIT License - Feel free to modify and distribute.

## Troubleshooting

1. **Temperature reading incorrect**: Verify Steinhart-Hart coefficients for your thermistor
2. **Fan not responding**: Check MOSFET gate voltage and ensure proper connections
3. **Fluctuating readings**: Enable the optional smoothing function
4. **Serial not working**: Verify baud rate matches your board

## References

- [Steinhart-Hart Equation](https://en.wikipedia.org/wiki/Steinhart%E2%80%93Hart_equation)
- [Arduino PWM Reference](https://www.arduino.cc/reference/en/language/functions/analog-io/analogwrite/)
- [ESP8266 PWM Documentation](https://arduino-esp8266.readthedocs.io/)

# LoRa Weather Station

ESP32-C6 based weather station that transmits sensor data via LoRa radio.

## Hardware Requirements

- ESP32-C6 development board with LoRa module (SX1262/SX1276)
- Weather sensors (e.g., BME280, DHT22)
- Appropriate antennas for LoRa frequency

## Pin Connections

### LoRa Module (Default Pins - adjust in menuconfig or lora.h)
- SCK: GPIO 4
- MISO: GPIO 5
- MOSI: GPIO 6
- CS: GPIO 7
- RST: GPIO 8
- DIO0: GPIO 9

### Weather Sensor (I2C)
- SCL: GPIO 22
- SDA: GPIO 21

## Building and Flashing

```bash
# Configure the project
idf.py menuconfig

# Build
idf.py build

# Flash to device
idf.py -p COMx flash monitor
```

## Configuration

Use `idf.py menuconfig` to configure:
- LoRa frequency (915 MHz for US, 868 MHz for EU)
- LoRa spreading factor and TX power
- GPIO pin assignments
- Transmission interval

## Data Format

Weather data is transmitted as 16 bytes:
- Bytes 0-3: Temperature (float, °C)
- Bytes 4-7: Humidity (float, %)
- Bytes 8-11: Pressure (float, hPa)
- Bytes 12-15: Timestamp (uint32_t)

## Next Steps

1. **Verify GPIO pins**: Check your board's pinout and update the pins in `lora.h` or via menuconfig
2. **Add sensor driver**: Replace placeholder code in `weather_sensor.c` with your actual sensor (BME280, DHT22, etc.)
3. **Test LoRa**: Verify the LoRa chip version matches (SX1262, SX1276, etc.)
4. **Adjust frequency**: Set correct frequency for your region (915/868/433 MHz)
5. **Create receiver**: Build matching receiver code for the other ESP32-C6 board

## Troubleshooting

- If LoRa initialization fails, check SPI pin connections
- Verify LoRa chip version in logs
- Ensure antenna is connected
- Check sensor I2C address matches your hardware

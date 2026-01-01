#ifndef WEATHER_SENSOR_HPP
#define WEATHER_SENSOR_HPP

#include <cstdint>
#include "esp_err.h"

// Weather data structure
struct WeatherData {
    float temperature;      // Celsius
    float humidity;         // Percentage
    float pressure;         // hPa
    uint32_t timestamp;     // Unix timestamp

    void toBytes(uint8_t *buffer) const;
    void fromBytes(const uint8_t *buffer);
};

class WeatherSensor {
public:
    WeatherSensor();
    ~WeatherSensor();

    esp_err_t init();
    esp_err_t read(WeatherData &data);

private:
    // Add sensor-specific members here
};

#endif // WEATHER_SENSOR_HPP

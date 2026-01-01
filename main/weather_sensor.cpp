#include "weather_sensor.hpp"
#include "esp_log.h"
#include "driver/i2c.h"
#include <cstring>
#include <ctime>

static const char *TAG = "WeatherSensor";

// I2C Configuration (adjust pins based on your board)
#define I2C_MASTER_SCL_IO    GPIO_NUM_22
#define I2C_MASTER_SDA_IO    GPIO_NUM_21
#define I2C_MASTER_NUM       I2C_NUM_0
#define I2C_MASTER_FREQ_HZ   100000

// BME280 I2C address (common sensor for temp/humidity/pressure)
#define BME280_I2C_ADDR      0x76

WeatherSensor::WeatherSensor() {
}

WeatherSensor::~WeatherSensor() {
}

esp_err_t WeatherSensor::init() {
    ESP_LOGI(TAG, "Initializing weather sensor...");

    // Configure I2C
    i2c_config_t conf = {};
    conf.mode = I2C_MODE_MASTER;
    conf.sda_io_num = I2C_MASTER_SDA_IO;
    conf.scl_io_num = I2C_MASTER_SCL_IO;
    conf.sda_pullup_en = GPIO_PULLUP_ENABLE;
    conf.scl_pullup_en = GPIO_PULLUP_ENABLE;
    conf.master.clk_speed = I2C_MASTER_FREQ_HZ;

    esp_err_t ret = i2c_param_config(I2C_MASTER_NUM, &conf);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "I2C parameter config failed");
        return ret;
    }

    ret = i2c_driver_install(I2C_MASTER_NUM, conf.mode, 0, 0, 0);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "I2C driver install failed");
        return ret;
    }

    // TODO: Initialize your specific sensor (BME280, DHT22, etc.)
    // This is a placeholder - add your sensor initialization code

    ESP_LOGI(TAG, "Weather sensor initialized");
    return ESP_OK;
}

esp_err_t WeatherSensor::read(WeatherData &data) {
    // TODO: Replace with actual sensor reading code
    // This is simulated data for testing purposes
    data.temperature = 25.5f;   // Celsius
    data.humidity = 60.0f;      // Percentage
    data.pressure = 1013.25f;   // hPa
    data.timestamp = static_cast<uint32_t>(std::time(nullptr));

    ESP_LOGI(TAG, "Temperature: %.2f°C, Humidity: %.2f%%, Pressure: %.2f hPa",
             data.temperature, data.humidity, data.pressure);

    return ESP_OK;
}

void WeatherData::toBytes(uint8_t *buffer) const {
    // Pack weather data into byte array for transmission
    // Format: [temp(4 bytes)] [humidity(4 bytes)] [pressure(4 bytes)] [timestamp(4 bytes)]
    
    std::memcpy(buffer, &temperature, sizeof(float));
    std::memcpy(buffer + 4, &humidity, sizeof(float));
    std::memcpy(buffer + 8, &pressure, sizeof(float));
    std::memcpy(buffer + 12, &timestamp, sizeof(uint32_t));
}

void WeatherData::fromBytes(const uint8_t *buffer) {
    // Unpack byte array into weather data structure
    std::memcpy(&temperature, buffer, sizeof(float));
    std::memcpy(&humidity, buffer + 4, sizeof(float));
    std::memcpy(&pressure, buffer + 8, sizeof(float));
    std::memcpy(&timestamp, buffer + 12, sizeof(uint32_t));
}

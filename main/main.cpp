#include <cstdio>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "nvs_flash.h"
#include "lora.hpp"
#include "weather_sensor.hpp"

static const char *TAG = "WeatherStation";

// Transmission interval (in seconds)
#define TRANSMIT_INTERVAL_SEC 60

extern "C" void app_main(void)
{
    esp_err_t ret;

    ESP_LOGI(TAG, "Starting LoRa Weather Station...");

    // Initialize NVS (needed for WiFi and other features)
    ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    // Create LoRa and sensor objects
    LoRa lora;
    WeatherSensor sensor;

    // Initialize LoRa
    ret = lora.init();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to initialize LoRa");
        return;
    }

    // Initialize weather sensor
    ret = sensor.init();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to initialize weather sensor");
        return;
    }

    ESP_LOGI(TAG, "Initialization complete. Starting transmission loop...");

    // Main loop
    WeatherData weather;
    uint8_t tx_buffer[16];  // Buffer for transmitting weather data
    
    while (1) {
        // Read sensor data
        ret = sensor.read(weather);
        if (ret == ESP_OK) {
            // Convert weather data to bytes
            weather.toBytes(tx_buffer);

            // Send via LoRa
            ESP_LOGI(TAG, "Transmitting weather data...");
            ret = lora.sendPacket(tx_buffer, sizeof(tx_buffer));
            if (ret == ESP_OK) {
                ESP_LOGI(TAG, "Data transmitted successfully");
            } else {
                ESP_LOGE(TAG, "Failed to transmit data");
            }
        } else {
            ESP_LOGE(TAG, "Failed to read sensor data");
        }

        // Wait before next transmission
        vTaskDelay(pdMS_TO_TICKS(TRANSMIT_INTERVAL_SEC * 1000));
    }
}

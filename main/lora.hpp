#ifndef LORA_HPP
#define LORA_HPP

#include <cstdint>
#include "driver/spi_master.h"
#include "esp_err.h"

// LoRa Configuration
#define LORA_DEFAULT_FREQUENCY      915000000  // 915 MHz (change to 868MHz for EU)
#define LORA_DEFAULT_SPREADING_FACTOR   7
#define LORA_DEFAULT_BANDWIDTH          125000
#define LORA_DEFAULT_CODING_RATE        5
#define LORA_DEFAULT_TX_POWER           17

// SPI Pin Configuration (adjust based on your board)
#define LORA_SCK_PIN    GPIO_NUM_9
#define LORA_MISO_PIN   GPIO_NUM_11
#define LORA_MOSI_PIN   GPIO_NUM_10
#define LORA_CS_PIN     GPIO_NUM_8
#define LORA_RST_PIN    GPIO_NUM_12
#define LORA_DIO0_PIN   GPIO_NUM_14

class LoRa {
public:
    LoRa();
    ~LoRa();

    esp_err_t init();
    esp_err_t sendPacket(uint8_t *data, uint8_t length);
    esp_err_t receivePacket(uint8_t *buffer, uint8_t *length, uint32_t timeout_ms);
    esp_err_t setFrequency(long frequency);
    esp_err_t setSpreadingFactor(uint8_t sf);
    esp_err_t setTxPower(uint8_t level);
    void sleep();
    void idle();

private:
    spi_device_handle_t spi_handle;
    
    void writeRegister(uint8_t reg, uint8_t value);
    uint8_t readRegister(uint8_t reg);
    void reset();
};

#endif // LORA_HPP

#include "lora.hpp"
#include "driver/gpio.h"
#include "driver/spi_master.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "LoRa";

// SX1262/SX1276 Register definitions
#define REG_FIFO                 0x00
#define REG_OP_MODE              0x01
#define REG_FRF_MSB              0x06
#define REG_FRF_MID              0x07
#define REG_FRF_LSB              0x08
#define REG_PA_CONFIG            0x09
#define REG_FIFO_ADDR_PTR        0x0D
#define REG_FIFO_TX_BASE_ADDR    0x0E
#define REG_FIFO_RX_BASE_ADDR    0x0F
#define REG_IRQ_FLAGS            0x12
#define REG_RX_NB_BYTES          0x13
#define REG_MODEM_CONFIG_1       0x1D
#define REG_MODEM_CONFIG_2       0x1E
#define REG_PAYLOAD_LENGTH       0x22
#define REG_MODEM_CONFIG_3       0x26
#define REG_DIO_MAPPING_1        0x40
#define REG_VERSION              0x42

// Operating modes
#define MODE_LONG_RANGE_MODE     0x80
#define MODE_SLEEP               0x00
#define MODE_STDBY               0x01
#define MODE_TX                  0x03
#define MODE_RX_CONTINUOUS       0x05

// IRQ flags
#define IRQ_TX_DONE_MASK         0x08
#define IRQ_RX_DONE_MASK         0x40

LoRa::LoRa() : spi_handle(nullptr) {
}

LoRa::~LoRa() {
    if (spi_handle) {
        spi_bus_remove_device(spi_handle);
    }
}

void LoRa::writeRegister(uint8_t reg, uint8_t value) {
    uint8_t tx_data[2] = {static_cast<uint8_t>(reg | 0x80), value};
    spi_transaction_t trans = {};
    trans.length = 16;
    trans.tx_buffer = tx_data;
    
    gpio_set_level(LORA_CS_PIN, 0);
    spi_device_transmit(spi_handle, &trans);
    gpio_set_level(LORA_CS_PIN, 1);
}

uint8_t LoRa::readRegister(uint8_t reg) {
    uint8_t tx_data[2] = {static_cast<uint8_t>(reg & 0x7F), 0x00};
    uint8_t rx_data[2] = {0};
    spi_transaction_t trans = {};
    trans.length = 16;
    trans.tx_buffer = tx_data;
    trans.rx_buffer = rx_data;
    
    gpio_set_level(LORA_CS_PIN, 0);
    spi_device_transmit(spi_handle, &trans);
    gpio_set_level(LORA_CS_PIN, 1);
    return rx_data[1];
}

void LoRa::reset() {
    gpio_set_level(LORA_RST_PIN, 0);
    vTaskDelay(pdMS_TO_TICKS(10));
    gpio_set_level(LORA_RST_PIN, 1);
    vTaskDelay(pdMS_TO_TICKS(10));
}

esp_err_t LoRa::init() {
    ESP_LOGI(TAG, "Initializing LoRa...");

    // Configure reset pin
    gpio_config_t rst_config = {};
    rst_config.pin_bit_mask = (1ULL << LORA_RST_PIN);
    rst_config.mode = GPIO_MODE_OUTPUT;
    rst_config.pull_up_en = GPIO_PULLUP_DISABLE;
    rst_config.pull_down_en = GPIO_PULLDOWN_DISABLE;
    rst_config.intr_type = GPIO_INTR_DISABLE;
    gpio_config(&rst_config);

    // Configure CS pin
    gpio_config_t cs_config = {};
    cs_config.pin_bit_mask = (1ULL << LORA_CS_PIN);
    cs_config.mode = GPIO_MODE_OUTPUT;
    cs_config.pull_up_en = GPIO_PULLUP_DISABLE;
    cs_config.pull_down_en = GPIO_PULLDOWN_DISABLE;
    cs_config.intr_type = GPIO_INTR_DISABLE;
    gpio_config(&cs_config);
    gpio_set_level(LORA_CS_PIN, 1);

    // Configure SPI
    spi_bus_config_t bus_config = {};
    bus_config.mosi_io_num = LORA_MOSI_PIN;
    bus_config.miso_io_num = LORA_MISO_PIN;
    bus_config.sclk_io_num = LORA_SCK_PIN;
    bus_config.quadwp_io_num = -1;
    bus_config.quadhd_io_num = -1;

    esp_err_t ret = spi_bus_initialize(SPI2_HOST, &bus_config, SPI_DMA_CH_AUTO);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to initialize SPI bus");
        return ret;
    }

    spi_device_interface_config_t dev_config = {};
    dev_config.clock_speed_hz = 8000000;  // 8 MHz
    dev_config.mode = 0;
    dev_config.spics_io_num = -1;  // We'll handle CS manually
    dev_config.queue_size = 1;

    ret = spi_bus_add_device(SPI2_HOST, &dev_config, &spi_handle);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to add SPI device");
        return ret;
    }

    // Reset the LoRa module
    reset();

    // Check version
    uint8_t version = readRegister(REG_VERSION);
    ESP_LOGI(TAG, "LoRa chip version: 0x%02x", version);

    // Set to sleep mode
    sleep();

    // Set LoRa mode
    writeRegister(REG_OP_MODE, MODE_LONG_RANGE_MODE | MODE_SLEEP);
    vTaskDelay(pdMS_TO_TICKS(10));

    // Set to standby mode
    idle();

    // Set frequency
    setFrequency(LORA_DEFAULT_FREQUENCY);

    // Set spreading factor
    setSpreadingFactor(LORA_DEFAULT_SPREADING_FACTOR);

    // Set bandwidth and coding rate
    writeRegister(REG_MODEM_CONFIG_1, 0x72);  // BW=125kHz, CR=4/5, Implicit Header OFF

    // Set preamble length
    writeRegister(REG_MODEM_CONFIG_2, (LORA_DEFAULT_SPREADING_FACTOR << 4) | 0x04);

    // Set TX power
    setTxPower(LORA_DEFAULT_TX_POWER);

    // Set FIFO pointers
    writeRegister(REG_FIFO_TX_BASE_ADDR, 0);
    writeRegister(REG_FIFO_RX_BASE_ADDR, 0);

    ESP_LOGI(TAG, "LoRa initialization complete");
    return ESP_OK;
}

esp_err_t LoRa::setFrequency(long frequency) {
    uint64_t frf = ((uint64_t)frequency << 19) / 32000000;
    writeRegister(REG_FRF_MSB, (uint8_t)(frf >> 16));
    writeRegister(REG_FRF_MID, (uint8_t)(frf >> 8));
    writeRegister(REG_FRF_LSB, (uint8_t)(frf >> 0));
    ESP_LOGI(TAG, "Frequency set to %ld Hz", frequency);
    return ESP_OK;
}

esp_err_t LoRa::setSpreadingFactor(uint8_t sf) {
    if (sf < 6 || sf > 12) {
        return ESP_ERR_INVALID_ARG;
    }
    writeRegister(REG_MODEM_CONFIG_2, (sf << 4) | 0x04);
    ESP_LOGI(TAG, "Spreading factor set to %d", sf);
    return ESP_OK;
}

esp_err_t LoRa::setTxPower(uint8_t level) {
    if (level > 17) {
        level = 17;
    }
    writeRegister(REG_PA_CONFIG, 0x80 | (level - 2));
    return ESP_OK;
}

void LoRa::idle() {
    writeRegister(REG_OP_MODE, MODE_LONG_RANGE_MODE | MODE_STDBY);
}

void LoRa::sleep() {
    writeRegister(REG_OP_MODE, MODE_LONG_RANGE_MODE | MODE_SLEEP);
}

esp_err_t LoRa::sendPacket(uint8_t *data, uint8_t length) {
    // Put in standby mode
    idle();

    // Set FIFO pointer to TX base
    writeRegister(REG_FIFO_ADDR_PTR, 0);

    // Write data to FIFO
    for (uint8_t i = 0; i < length; i++) {
        writeRegister(REG_FIFO, data[i]);
    }

    // Set payload length
    writeRegister(REG_PAYLOAD_LENGTH, length);

    // Start transmission
    writeRegister(REG_OP_MODE, MODE_LONG_RANGE_MODE | MODE_TX);

    // Wait for TX done
    uint32_t timeout = 5000;  // 5 seconds
    while (timeout--) {
        uint8_t irq_flags = readRegister(REG_IRQ_FLAGS);
        if (irq_flags & IRQ_TX_DONE_MASK) {
            // Clear IRQ flag
            writeRegister(REG_IRQ_FLAGS, IRQ_TX_DONE_MASK);
            idle();
            ESP_LOGI(TAG, "Packet sent successfully");
            return ESP_OK;
        }
        vTaskDelay(pdMS_TO_TICKS(1));
    }

    ESP_LOGE(TAG, "TX timeout");
    return ESP_ERR_TIMEOUT;
}

esp_err_t LoRa::receivePacket(uint8_t *buffer, uint8_t *length, uint32_t timeout_ms) {
    // Put in continuous RX mode
    writeRegister(REG_OP_MODE, MODE_LONG_RANGE_MODE | MODE_RX_CONTINUOUS);

    uint32_t start_time = xTaskGetTickCount();
    while ((xTaskGetTickCount() - start_time) < pdMS_TO_TICKS(timeout_ms)) {
        uint8_t irq_flags = readRegister(REG_IRQ_FLAGS);
        if (irq_flags & IRQ_RX_DONE_MASK) {
            // Clear IRQ flag
            writeRegister(REG_IRQ_FLAGS, IRQ_RX_DONE_MASK);

            // Get packet length
            uint8_t packet_length = readRegister(REG_RX_NB_BYTES);
            
            // Get FIFO pointer
            uint8_t fifo_addr = readRegister(REG_FIFO_ADDR_PTR);
            writeRegister(REG_FIFO_ADDR_PTR, fifo_addr);

            // Read packet
            for (uint8_t i = 0; i < packet_length; i++) {
                buffer[i] = readRegister(REG_FIFO);
            }
            *length = packet_length;

            idle();
            ESP_LOGI(TAG, "Packet received, length: %d", packet_length);
            return ESP_OK;
        }
        vTaskDelay(pdMS_TO_TICKS(10));
    }

    idle();
    return ESP_ERR_TIMEOUT;
}

#ifndef MADBIT_PDM_MIC_CAPTURE_H
#define MADBIT_PDM_MIC_CAPTURE_H

#include <Arduino.h>
#include <driver/gpio.h>
#include <driver/i2s_pdm.h>
#include <driver/i2s_std.h>
#include <string.h>

// Cardputer internal PDM microphone: CLK=GPIO43, DATA=GPIO46.
inline void resetCardputerAudioPins() {
    gpio_reset_pin(GPIO_NUM_43);
    gpio_reset_pin(GPIO_NUM_46);
}

class PdmMicCapture {
public:
    bool begin(uint32_t sampleRate) {
        end();
        // GPIO43 is shared with the speaker; reset the pin matrix before PDM capture.
        delay(50);
        resetCardputerAudioPins();
        delay(10);
        i2s_chan_config_t channelConfig =
            I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0, I2S_ROLE_MASTER);
        channelConfig.dma_desc_num = 8;
        channelConfig.dma_frame_num = 256;
        esp_err_t err = i2s_new_channel(&channelConfig, nullptr, &channel_);
        if (err != ESP_OK) return false;

        i2s_pdm_rx_slot_config_t slotConfig =
            I2S_PDM_RX_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT,
                                           I2S_SLOT_MODE_MONO);
        slotConfig.slot_bit_width = I2S_SLOT_BIT_WIDTH_16BIT;
        // Matches the Cardputer spectrum app's right PDM channel.
        slotConfig.slot_mask = I2S_PDM_SLOT_RIGHT;
        const i2s_pdm_rx_config_t pdmConfig = {
            .clk_cfg = I2S_PDM_RX_CLK_DEFAULT_CONFIG(sampleRate),
            .slot_cfg = slotConfig,
            .gpio_cfg = {
                .clk = static_cast<gpio_num_t>(43),
                .din = static_cast<gpio_num_t>(46),
                .invert_flags = {.clk_inv = false},
            },
        };
        err = i2s_channel_init_pdm_rx_mode(channel_, &pdmConfig);
        if (err == ESP_OK) err = i2s_channel_enable(channel_);
        if (err != ESP_OK) {
            i2s_del_channel(channel_);
            channel_ = nullptr;
            return false;
        }

        stopping_ = false;
        busy_ = false;
        completed_ = false;
        samplesCopied_ = 0;
        if (xTaskCreatePinnedToCore(workerEntry, "pdm_mic", 3072, this, 3,
                                     &worker_, 1) != pdPASS) {
            i2s_channel_disable(channel_);
            i2s_del_channel(channel_);
            channel_ = nullptr;
            return false;
        }
        return true;
    }

    void end() {
        if (worker_) {
            stopping_ = true;
            const TickType_t started = xTaskGetTickCount();
            while (worker_ && xTaskGetTickCount() - started < pdMS_TO_TICKS(400)) {
                vTaskDelay(1);
            }
            if (worker_) {
                // The worker's read has a bounded timeout; wait for it to exit.
                while (worker_) vTaskDelay(1);
            }
        }
        if (channel_) {
            i2s_channel_disable(channel_);
            i2s_del_channel(channel_);
            channel_ = nullptr;
        }
        busy_ = false;
        completed_ = false;
    }

    bool request(int16_t* destination, size_t count) {
        if (!channel_ || !worker_ || !destination || !count || busy_) return false;
        destination_ = destination;
        count_ = count;
        samplesCopied_ = 0;
        completed_ = false;
        readOk_ = false;
        busy_ = true;
        return true;
    }

    bool busy() const { return busy_; }

    bool takeResult() {
        if (!completed_) return false;
        completed_ = false;
        return readOk_;
    }

    bool running() const { return channel_ && worker_ && !stopping_; }

private:
    static void workerEntry(void* context) {
        static_cast<PdmMicCapture*>(context)->workerLoop();
    }

    void workerLoop() {
        int16_t dmaSamples[256];
        for (;;) {
            if (stopping_) break;

            size_t bytesRead = 0;
            const esp_err_t err = i2s_channel_read(
                channel_, dmaSamples, sizeof(dmaSamples), &bytesRead, 100);
            if (err != ESP_OK || bytesRead < sizeof(int16_t) || !busy_) {
                continue;
            }

            const size_t available = bytesRead / sizeof(int16_t);
            const size_t remaining = count_ - samplesCopied_;
            const size_t toCopy = available < remaining ? available : remaining;
            memcpy(destination_ + samplesCopied_, dmaSamples,
                   toCopy * sizeof(int16_t));
            samplesCopied_ += toCopy;
            if (samplesCopied_ == count_) {
                readOk_ = true;
                busy_ = false;
                completed_ = true;
            }
        }
        worker_ = nullptr;
        vTaskDelete(nullptr);
    }

    i2s_chan_handle_t channel_ = nullptr;
    TaskHandle_t worker_ = nullptr;
    int16_t* destination_ = nullptr;
    size_t count_ = 0;
    size_t samplesCopied_ = 0;
    volatile bool stopping_ = false;
    volatile bool busy_ = false;
    volatile bool completed_ = false;
    volatile bool readOk_ = false;
};

inline PdmMicCapture& pdmMicCapture() {
    static PdmMicCapture capture;
    return capture;
}

#endif

#include "RgbDisplay.h"

#include <Tactility/Log.h>

#include <esp_err.h>
#include <esp_lcd_panel_rgb.h>
#include <esp_lcd_panel_ops.h>
#include <esp_lvgl_port.h>
#include <Tactility/Check.h>
#include <Tactility/hal/touch/TouchDevice.h>

constexpr auto TAG = "RgbDisplay";

RgbDisplay::~RgbDisplay() {
    if (displayDriver != nullptr && displayDriver.use_count() > 1) {
        tt_crash("DisplayDriver is still in use. This will cause memory access violations.");
    }
}

bool RgbDisplay::start() {
    TT_LOG_I(TAG, "Starting");

    if (esp_lcd_new_rgb_panel(&configuration->panelConfig, &panelHandle) != ESP_OK) {
        TT_LOG_E(TAG, "Failed to create panel");
        return false;
    }

    if (esp_lcd_panel_reset(panelHandle) != ESP_OK) {
        TT_LOG_E(TAG, "Failed to reset panel");
        return false;
    }

    if (esp_lcd_panel_init(panelHandle) != ESP_OK) {
        TT_LOG_E(TAG, "Failed to init panel");
        return false;
    }

    if (esp_lcd_panel_swap_xy(panelHandle, configuration->swapXY) != ESP_OK) {
        TT_LOG_E(TAG, "Failed to swap XY");
        return false;
    }

    if (esp_lcd_panel_mirror(panelHandle, configuration->mirrorX, configuration->mirrorY) != ESP_OK) {
        TT_LOG_E(TAG, "Failed to set panel to mirror");
        return false;
    }

    if (esp_lcd_panel_invert_color(panelHandle, configuration->invertColor) != ESP_OK) {
        TT_LOG_E(TAG, "Failed to set panel to invert");
        return false;
    }

    return true;
}

bool RgbDisplay::stop() {
    if (lvglDisplay != nullptr) {
        stopLvgl();
        lvglDisplay = nullptr;
    }

    if (panelHandle != nullptr && esp_lcd_panel_del(panelHandle) != ESP_OK) {
        return false;
    }

    if (displayDriver != nullptr && displayDriver.use_count() > 1) {
        TT_LOG_W(TAG, "DisplayDriver is still in use.");
    }

    auto touch_device = getTouchDevice();
    if (touch_device != nullptr) {
        touch_device->startLvgl(lvglDisplay);
    }

    return true;
}


bool RgbDisplay::startLvgl() {
    assert(lvglDisplay == nullptr);

    if (displayDriver != nullptr && displayDriver.use_count() > 1) {
        TT_LOG_W(TAG, "DisplayDriver is still in use.");
    }

    auto display_config = getLvglPortDisplayConfig();

    const lvgl_port_display_rgb_cfg_t rgb_config = {
        .flags = {
            .bb_mode = configuration->bufferConfiguration.bounceBufferMode,
            .avoid_tearing = configuration->bufferConfiguration.avoidTearing
        }
    };

    lvglDisplay = lvgl_port_add_disp_rgb(&display_config, &rgb_config);
    TT_LOG_I(TAG, "Finished");

    auto touch_device = getTouchDevice();
    if (touch_device != nullptr) {
        touch_device->startLvgl(lvglDisplay);
    }

    return lvglDisplay != nullptr;
}

bool RgbDisplay::stopLvgl() {
    if (lvglDisplay == nullptr) {
        return false;
    }

    auto touch_device = getTouchDevice();
    if (touch_device != nullptr) {
        touch_device->stopLvgl();
    }

    lvgl_port_remove_disp(lvglDisplay);
    lvglDisplay = nullptr;

    return true;
}

lvgl_port_display_cfg_t RgbDisplay::getLvglPortDisplayConfig() const {
    lvgl_port_display_cfg_t config = {};
    config.io_handle = nullptr;
    config.panel_handle = panelHandle;
    config.control_handle = nullptr;
    config.buffer_size = configuration->bufferConfiguration.size;
    config.double_buffer = configuration->bufferConfiguration.doubleBuffer;
    config.trans_size = 0;
    config.hres = configuration->panelConfig.timings.h_res;
    config.vres = configuration->panelConfig.timings.v_res;
    config.monochrome = false;
    config.rotation.swap_xy = configuration->swapXY;
    config.rotation.mirror_x = configuration->mirrorX;
    config.rotation.mirror_y = configuration->mirrorY;
    config.color_format = configuration->colorFormat;
    config.flags.buff_dma = !configuration->bufferConfiguration.useSpi;
    config.flags.buff_spiram = configuration->bufferConfiguration.useSpi;
    config.flags.sw_rotate = false;
    config.flags.swap_bytes = false;
    config.flags.full_refresh = false;
    config.flags.direct_mode = false;
    return config;
}


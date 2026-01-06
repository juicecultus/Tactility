#include "EpdiyDisplay.h"
#include <Tactility/LogEsp.h>
#include <Tactility/hal/touch/TouchDevice.h>

#ifdef ESP_PLATFORM
#include <esp_heap_caps.h>
#endif

#define TAG "EpdiyDisplay"

EpdiyDisplay::~EpdiyDisplay() {
    stop();
}

bool EpdiyDisplay::start() {
    if (epdInitialized) return true;

    epd_init(configuration.board, configuration.displayType, EPD_OPTIONS_DEFAULT);
    
    // Rotate the epdiy drawing coordinates so that the logical page is portrait
    epd_set_rotation(EPD_ROT_INVERTED_PORTRAIT);
    epd_set_lcd_pixel_clock_MHz(5);

    hl = epd_hl_init(EPD_BUILTIN_WAVEFORM);
    epd_hl_set_all_white(&hl);

    epd_poweron();
    epd_fullclear(&hl, 25);
    epd_poweroff();

    epdInitialized = true;
    return true;
}

bool EpdiyDisplay::stop() {
    if (lvglDisplay) {
        stopLvgl();
    }
    if (epdInitialized) {
        epd_deinit();
        epdInitialized = false;
    }
    return true;
}

static void flush_cb(lv_display_t* disp, const lv_area_t* area, uint8_t* px_map) {
    EpdiyDisplay* self = (EpdiyDisplay*)lv_display_get_user_data(disp);
    
    int32_t width = area->x2 - area->x1 + 1;
    int32_t height = area->y2 - area->y1 + 1;

    // We use the highlevel API's framebuffer
    uint8_t* fb = epd_hl_get_framebuffer(&self->getHighlevelState());

    // LVGL L8 is 8-bit grayscale (0=black, 255=white)
    // We need to write 4-bit pixels to the epdiy framebuffer.
    // epdiy internal framebuffer is typically 960x540 physical 4bpp.
    // The Screen::set_pixel_nibble_screen logic from EPub-M5Stack-Paper-S3
    // handled the rotation mapping.
    
    for (int32_t y = area->y1; y <= area->y2; y++) {
        for (int32_t x = area->x1; x <= area->x2; x++) {
            uint8_t gray8 = px_map[(y - area->y1) * width + (x - area->x1)];
            uint8_t nibble = gray8 >> 4; // 0..15

            // Physical EPD size is 960x540. Logical screen is 540x960.
            // Rotation is EPD_ROT_INVERTED_PORTRAIT.
            // x_phys = y
            // y_phys = 539 - x
            
            int phys_x = y;
            int phys_y = 539 - x;

            uint8_t * buf_ptr = &fb[phys_y * (960 / 2) + (phys_x >> 1)];
            if (phys_x & 1) {
                *buf_ptr = (uint8_t)((*buf_ptr & 0x0F) | ((nibble & 0x0F) << 4));
            } else {
                *buf_ptr = (uint8_t)((*buf_ptr & 0xF0) | (nibble & 0x0F));
            }
        }
    }

    // epd_hl_update_area() performs its own inverse-rotation/cropping logic. Passing a partially
    // transformed rectangle can result in updating the wrong region. Refresh the full physical
    // screen to ensure changes become visible.
    EpdRect epd_area = epd_full_screen();

    epd_poweron();
    // Using GL16 for faster (non-flashing) partial updates
    epd_hl_update_area(&self->getHighlevelState(), MODE_GL16, 25, epd_area);
    epd_poweroff();

    lv_display_flush_ready(disp);
}

bool EpdiyDisplay::startLvgl() {
    if (lvglDisplay != nullptr) {
        return true;
    }

    lvglDisplay = lv_display_create(configuration.horizontalResolution, configuration.verticalResolution);
    if (lvglDisplay == nullptr) {
        return false;
    }

    lv_display_set_color_format(lvglDisplay, LV_COLOR_FORMAT_L8);

    const uint32_t pixel_count = (uint32_t)(configuration.horizontalResolution * configuration.verticalResolution / 10);
    const uint32_t buf_size = pixel_count * (uint32_t)lv_color_format_get_size(LV_COLOR_FORMAT_L8);
    lvglBufSize = buf_size;

#ifdef ESP_PLATFORM
    lvglBuf1 = heap_caps_malloc(buf_size, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
#else
    lvglBuf1 = malloc(buf_size);
#endif
    if (lvglBuf1 == nullptr) {
        lv_display_delete(lvglDisplay);
        lvglDisplay = nullptr;
        return false;
    }

    lvglBuf2 = nullptr;
    lv_display_set_buffers(lvglDisplay, lvglBuf1, lvglBuf2, buf_size, LV_DISPLAY_RENDER_MODE_PARTIAL);

    lv_display_set_user_data(lvglDisplay, this);
    lv_display_set_flush_cb(lvglDisplay, flush_cb);

    if (configuration.touch && configuration.touch->supportsLvgl()) {
        configuration.touch->startLvgl(lvglDisplay);
    }

    return true;
}

bool EpdiyDisplay::stopLvgl() {
    if (lvglDisplay) {
        if (configuration.touch) {
            configuration.touch->stopLvgl();
        }
        lv_display_delete(lvglDisplay);
        lvglDisplay = nullptr;
    }

    if (lvglBuf1 != nullptr) {
        free(lvglBuf1);
        lvglBuf1 = nullptr;
    }

    if (lvglBuf2 != nullptr) {
        free(lvglBuf2);
        lvglBuf2 = nullptr;
    }

    lvglBufSize = 0;

    return true;
}

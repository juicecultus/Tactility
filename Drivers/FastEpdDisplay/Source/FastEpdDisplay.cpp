#include "FastEpdDisplay.h"

#include <Tactility/LogEsp.h>

#include <cstring>

#ifdef ESP_PLATFORM
#include <esp_heap_caps.h>
#endif

#define TAG "FastEpdDisplay"

FastEpdDisplay::~FastEpdDisplay() {
    stop();
}

void FastEpdDisplay::requestRefreshHint(RefreshHint hint) {
    if (hint == RefreshHint::ManualRefresh) {
        if (hasSeenFullFrame) {
            // fullUpdate clears screen then renders content from pCurrent buffer
            if (epd.fullUpdate(CLEAR_SLOW, false, nullptr) == BBEP_SUCCESS) {
                TT_LOG_I(TAG, "Manual fullUpdate(CLEAR_SLOW) triggered");
                partialCount = 0;
            }
        }
        return;
    }

    if (hint != RefreshHint::Transition) {
        return;
    }

    transitionRefreshPending = true;
    flushCountSinceTransition = 0;
    transitionRequestTick = lv_tick_get();

    if (nativeWidth > 0 && touchedNativeColumns.size() == (size_t)nativeWidth) {
        memset(touchedNativeColumns.data(), 0, (size_t)nativeWidth);
    }
    touchedNativeColumnCount = 0;
}

void FastEpdDisplay::flush_cb(lv_display_t* disp, const lv_area_t* area, uint8_t* px_map) {
    auto* self = static_cast<FastEpdDisplay*>(lv_display_get_user_data(disp));

    const uint32_t now_tick = lv_tick_get();
    const bool isActive = (self->lastFlushTick != 0) && ((now_tick - self->lastFlushTick) <= 250);
    self->lastFlushTick = now_tick;

    const int32_t width = area->x2 - area->x1 + 1;

    // LVGL logical resolution is portrait (540x960). FastEPD PaperS3 native is landscape (960x540).
    // Keep FastEPD at rotation 0 and do the coordinate transform ourselves.
    // For a 90° clockwise transform:
    //  x_native = y
    //  y_native = (native_height - 1) - x
    const int native_width = self->epd.width();
    const int native_height = self->epd.height();

    // Compute the native line range that will be affected by this flush.
    // With our mapping y_native = (native_height - 1) - x
    // So x range maps to y_native range.
    int start_line = (native_height - 1) - (int)area->x2;
    int end_line = (native_height - 1) - (int)area->x1;
    if (start_line > end_line) {
        const int tmp = start_line;
        start_line = end_line;
        end_line = tmp;
    }
    if (start_line < 0) start_line = 0;
    if (end_line >= native_height) end_line = native_height - 1;

    for (int32_t y = area->y1; y <= area->y2; y++) {
        for (int32_t x = area->x1; x <= area->x2; x++) {
            const uint8_t gray8 = px_map[(y - area->y1) * width + (x - area->x1)];
            const uint8_t color = (gray8 > 127) ? BBEP_WHITE : BBEP_BLACK;

            const int x_native = y;
            const int y_native = (native_height - 1) - x;

            // Be defensive: any out-of-range drawPixelFast will corrupt memory.
            if (x_native < 0 || x_native >= native_width || y_native < 0 || y_native >= native_height) {
                continue;
            }
            self->epd.drawPixelFast(x_native, y_native, color);
        }
    }

    if (start_line <= end_line) {
        self->epd.partialUpdate(false, start_line, end_line);
        self->partialCount++;

        if (!self->hasSeenFullFrame) {
            if (self->nativeWidth <= 0 || self->nativeWidth != native_width || self->touchedNativeColumns.size() != (size_t)native_width) {
                self->nativeWidth = native_width;
                self->touchedNativeColumns.assign((size_t)native_width, 0);
                self->touchedNativeColumnCount = 0;
            }

            int start_col = (int)area->y1;
            int end_col = (int)area->y2;
            if (start_col < 0) start_col = 0;
            if (end_col >= self->nativeWidth) end_col = self->nativeWidth - 1;
            if (start_col <= end_col) {
                for (int col = start_col; col <= end_col; col++) {
                    if (self->touchedNativeColumns[(size_t)col] == 0) {
                        self->touchedNativeColumns[(size_t)col] = 1;
                        self->touchedNativeColumnCount++;
                    }
                }
            }

            if (self->nativeWidth > 0 && self->touchedNativeColumnCount >= (uint32_t)self->nativeWidth) {
                self->hasSeenFullFrame = true;
                self->hasSeenFullFrameTick = now_tick;
                self->partialCount = 0;
                TT_LOG_I(TAG, "hasSeenFullFrame=true, partialCount reset");
            }
        }

        if (self->transitionRefreshPending) {
            if (self->nativeWidth <= 0) {
                self->nativeWidth = native_width;
                self->touchedNativeColumns.assign((size_t)native_width, 0);
            }

            self->flushCountSinceTransition++;

            int start_col = (int)area->y1;
            int end_col = (int)area->y2;
            if (start_col < 0) start_col = 0;
            if (end_col >= self->nativeWidth) end_col = self->nativeWidth - 1;
            if (start_col <= end_col && self->touchedNativeColumns.size() == (size_t)self->nativeWidth) {
                for (int col = start_col; col <= end_col; col++) {
                    if (self->touchedNativeColumns[(size_t)col] == 0) {
                        self->touchedNativeColumns[(size_t)col] = 1;
                        self->touchedNativeColumnCount++;
                    }
                }
            }
        }
    }

    if (self->transitionRefreshPending) {
        const bool hasMinFlushes = self->flushCountSinceTransition >= self->configuration.transitionMinFlushCount;
        const bool transitionHasFullCoverage =
            (self->nativeWidth > 0) &&
            (self->touchedNativeColumnCount >= (uint32_t)self->nativeWidth);

        if (hasMinFlushes && transitionHasFullCoverage) {
            self->transitionRefreshPending = false;
            self->partialCount = 0;
            TT_LOG_I(TAG, "fullUpdate(transition) triggered after %lu flushes", (unsigned long)self->flushCountSinceTransition);
            if (self->epd.fullUpdate(self->configuration.transitionFullRefreshClearMode, false, nullptr) != BBEP_SUCCESS) {
                TT_LOG_W(TAG, "FastEPD fullUpdate(transition) failed");
            }
        } else if (
            (self->configuration.transitionFullRefreshTimeoutMs > 0) &&
            ((now_tick - self->transitionRequestTick) > self->configuration.transitionFullRefreshTimeoutMs)
        ) {
            self->transitionRefreshPending = false;
            TT_LOG_I(TAG, "Transition refresh cancelled (timeout, flushes=%lu)", (unsigned long)self->flushCountSinceTransition);
        }
    } else {
        const uint32_t periodicThreshold = isActive
            ? self->configuration.periodicFullRefreshPartialsActive
            : self->configuration.periodicFullRefreshPartialsIdle;

        const bool warmupComplete = (self->configuration.periodicRefreshWarmupMs == 0) ||
            ((now_tick - self->hasSeenFullFrameTick) >= self->configuration.periodicRefreshWarmupMs);

        if (self->hasSeenFullFrame && warmupComplete && periodicThreshold > 0 && self->partialCount >= periodicThreshold) {
            self->partialCount = 0;
            TT_LOG_I(TAG, "fullUpdate(periodic) triggered, threshold=%lu", (unsigned long)periodicThreshold);
            if (self->epd.fullUpdate(self->configuration.periodicFullRefreshClearMode, false, nullptr) != BBEP_SUCCESS) {
                TT_LOG_W(TAG, "FastEPD fullUpdate(periodic) failed");
            }
        }
    }

    lv_display_flush_ready(disp);
}

bool FastEpdDisplay::start() {
    if (initialized) {
        return true;
    }

    const int rc = epd.initPanel(BB_PANEL_M5PAPERS3, configuration.busSpeedHz);
    if (rc != BBEP_SUCCESS) {
        TT_LOG_E(TAG, "FastEPD initPanel failed rc=%d", rc);
        return false;
    }

    if (epd.setMode(BB_MODE_1BPP) != BBEP_SUCCESS) {
        TT_LOG_E(TAG, "FastEPD setMode(BB_MODE_1BPP) failed");
        return false;
    }

    nativeWidth = epd.width();
    touchedNativeColumns.assign((size_t)nativeWidth, 0);
    touchedNativeColumnCount = 0;
    partialCount = 0;
    flushCountSinceTransition = 0;
    transitionRefreshPending = false;
    lastFlushTick = 0;
    transitionRequestTick = 0;
    hasSeenFullFrame = false;
    hasSeenFullFrameTick = 0;

    // Keep FastEPD at rotation 0. LVGL-to-native mapping is handled in flush_cb.

    // Ensure previous/current buffers are in sync so partialUpdate diffs work correctly.
    // Do NOT call fullUpdate here - let LVGL draw first, then periodic/transition refresh will clean up.
    if (epd.einkPower(1) != BBEP_SUCCESS) {
        TT_LOG_W(TAG, "FastEPD einkPower(1) failed");
    } else {
        epd.fillScreen(BBEP_WHITE);

        const int native_width = epd.width();
        const int native_height = epd.height();
        const size_t bytes_per_row = (size_t)(native_width + 7) / 8;
        const size_t plane_size = bytes_per_row * (size_t)native_height;

        if (epd.currentBuffer() && epd.previousBuffer()) {
            memcpy(epd.previousBuffer(), epd.currentBuffer(), plane_size);
        }
    }

    initialized = true;
    return true;
}

bool FastEpdDisplay::stop() {
    if (lvglDisplay) {
        stopLvgl();
    }

    if (initialized) {
        epd.deInit();
        initialized = false;
    }

    return true;
}

bool FastEpdDisplay::startLvgl() {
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
    lv_display_set_flush_cb(lvglDisplay, FastEpdDisplay::flush_cb);

    if (configuration.touch && configuration.touch->supportsLvgl()) {
        configuration.touch->startLvgl(lvglDisplay);
    }

    return true;
}

bool FastEpdDisplay::stopLvgl() {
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

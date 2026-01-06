#ifdef ESP_PLATFORM

#include "Tactility/hal/Device.h"

#include <Tactility/app/crashdiagnostics/QrHelpers.h>
#include <Tactility/app/crashdiagnostics/QrUrl.h>
#include <Tactility/app/launcher/Launcher.h>
#include <Tactility/lvgl/Color.h>
#include <Tactility/lvgl/Style.h>
#include <Tactility/lvgl/Statusbar.h>
#include <Tactility/service/loader/Loader.h>

#include <lvgl.h>
#include <qrcode.h>

#define TAG "CrashDiagnostics"

namespace tt::app::crashdiagnostics {

extern const AppManifest manifest;

void onContinuePressed(TT_UNUSED lv_event_t* event) {
    stop(manifest.appId);
    launcher::start();
}

class CrashDiagnosticsApp : public App {

public:

    void onShow(AppContext& app, lv_obj_t* parent) override {
        lv_obj_set_flex_flow(parent, LV_FLEX_FLOW_COLUMN);
        lv_obj_set_style_pad_row(parent, 0, LV_STATE_DEFAULT);

        auto* main_wrapper = lv_obj_create(parent);
        lv_obj_set_width(main_wrapper, LV_PCT(100));
        lv_obj_set_flex_grow(main_wrapper, 1);
        lv_obj_set_flex_flow(main_wrapper, LV_FLEX_FLOW_COLUMN);
        lv_obj_set_style_pad_all(main_wrapper, 8, LV_STATE_DEFAULT);
        lv_obj_set_style_border_width(main_wrapper, 0, LV_STATE_DEFAULT);
        lvgl::obj_set_style_bg_invisible(main_wrapper);

        auto* display = lv_obj_get_display(parent);
        int32_t screen_height = lv_display_get_vertical_resolution(display) - lvgl::STATUSBAR_HEIGHT;

        lv_obj_add_event_cb(main_wrapper, onContinuePressed, LV_EVENT_SHORT_CLICKED, nullptr);
        auto* top_label = lv_label_create(main_wrapper);
        lvgl::obj_set_style_text_visible(top_label);
        lv_label_set_text(top_label, "Oops! We've crashed ..."); // TODO: Funny messages
        lv_obj_align(top_label, LV_ALIGN_TOP_MID, 0, 0);

        auto* bottom_label = lv_label_create(main_wrapper);
        lvgl::obj_set_style_text_visible(bottom_label);
        if (hal::hasDevice(hal::Device::Type::Touch)) {
            lv_label_set_text(bottom_label, "Tap screen to continue");
        } else {
            lv_label_set_text(bottom_label, "Reboot device to continue");
        }
        lv_obj_align(bottom_label, LV_ALIGN_BOTTOM_MID, 0, 0);

        std::string url = getUrlFromCrashData();
        TT_LOG_I(TAG, "%s", url.c_str());
        size_t url_length = url.length();

        int qr_version;
        if (!getQrVersionForBinaryDataLength(url_length, qr_version)) {
            TT_LOG_E(TAG, "QR is too large");
            stop(manifest.appId);
            return;
        }

        TT_LOG_I(TAG, "QR version %d (length: %d)", qr_version, url_length);
        auto qrcodeData = std::make_shared<uint8_t[]>(qrcode_getBufferSize(qr_version));
        if (qrcodeData == nullptr) {
            TT_LOG_E(TAG, "Failed to allocate QR buffer");
            stop();
            return;
        }

        QRCode qrcode;
        TT_LOG_I(TAG, "QR init text");
        if (qrcode_initText(&qrcode, qrcodeData.get(), qr_version, ECC_LOW, url.c_str()) != 0) {
            TT_LOG_E(TAG, "QR init text  failed");
            stop(manifest.appId);
            return;
        }

        TT_LOG_I(TAG, "QR size: %d", qrcode.size);

        // Calculate QR dot size
        int32_t top_label_height = lv_obj_get_height(top_label) + 2;
        int32_t bottom_label_height = lv_obj_get_height(bottom_label) + 2;
        TT_LOG_I(TAG, "Create canvas");
        int32_t available_height = screen_height - top_label_height - bottom_label_height - 16; // 16 for padding
        int32_t available_width = lv_display_get_horizontal_resolution(display) - 16;
        int32_t smallest_size = std::min(available_height, available_width);
        int32_t pixel_size;
        if (qrcode.size * 2 <= smallest_size) {
            pixel_size = 2;
        } else if (qrcode.size <= smallest_size) {
            pixel_size = 1;
        } else {
            TT_LOG_E(TAG, "QR code won't fit screen");
            stop(manifest.appId);
            return;
        }

        auto* canvas = lv_canvas_create(main_wrapper);
        lv_obj_set_size(canvas, pixel_size * qrcode.size, pixel_size * qrcode.size);
        lv_obj_align(canvas, LV_ALIGN_CENTER, 0, 0);
        lv_canvas_fill_bg(canvas, lv_color_background(), LV_OPA_COVER);
        lv_obj_set_content_height(canvas, qrcode.size * pixel_size);
        lv_obj_set_content_width(canvas, qrcode.size * pixel_size);

        TT_LOG_I(TAG, "Create draw buffer");
        auto* draw_buf = lv_draw_buf_create(pixel_size * qrcode.size, pixel_size * qrcode.size, LV_COLOR_FORMAT_RGB565, LV_STRIDE_AUTO);
        if (draw_buf == nullptr) {
            TT_LOG_E(TAG, "Draw buffer alloc");
            stop(manifest.appId);
            return;
        }

        lv_canvas_set_draw_buf(canvas, draw_buf);

        for (uint8_t y = 0; y < qrcode.size; y++) {
            for (uint8_t x = 0; x < qrcode.size; x++) {
                bool colored = qrcode_getModule(&qrcode, x, y);
                auto color = colored ? lv_color_foreground() : lv_color_background();
                int32_t pos_x = x * pixel_size;
                int32_t pos_y = y * pixel_size;
                for (int px = 0; px < pixel_size; px++) {
                    for (int py = 0; py < pixel_size; py++) {
                        lv_canvas_set_px(canvas, pos_x + px, pos_y + py, color, LV_OPA_COVER);
                    }
                }
            }
        }
    }
};

extern const AppManifest manifest = {
    .appId = "CrashDiagnostics",
    .appName = "Crash Diagnostics",
    .appCategory = Category::System,
    .appFlags = AppManifest::Flags::Hidden,
    .createApp = create<CrashDiagnosticsApp>
};

void start() {
    app::start(manifest.appId);
}

} // namespace

#endif
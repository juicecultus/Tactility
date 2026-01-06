#include "Tactility/app/App.h"
#include "Tactility/app/AppManifest.h"
#include <Tactility/lvgl/Style.h>
#include <Tactility/lvgl/Toolbar.h>

#include <Tactility/CoreDefines.h>
#include <Tactility/hal/usb/Usb.h>

#include <lvgl.h>

#define TAG "usb_settings"

namespace tt::app::usbsettings {

static void onRebootMassStorageSdmmc(TT_UNUSED lv_event_t* event) {
    hal::usb::rebootIntoMassStorageSdmmc();
}

// Flash reboot handler
static void onRebootMassStorageFlash(TT_UNUSED lv_event_t* event) {
    hal::usb::rebootIntoMassStorageFlash();
}

class UsbSettingsApp : public App {

    void onShow(AppContext& app, lv_obj_t* parent) override {
        lv_obj_set_flex_flow(parent, LV_FLEX_FLOW_COLUMN);
        lv_obj_set_style_pad_row(parent, 0, LV_STATE_DEFAULT);

        auto* toolbar = lvgl::toolbar_create(parent, app);

        // Create a wrapper container for buttons
        auto* wrapper = lv_obj_create(parent);
        lv_obj_set_flex_flow(wrapper, LV_FLEX_FLOW_COLUMN);
        lv_obj_set_flex_align(wrapper, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
        lv_obj_set_width(wrapper, LV_PCT(100));
        lv_obj_set_flex_grow(wrapper, 1);
        lv_obj_set_style_pad_all(wrapper, 8, LV_STATE_DEFAULT);
        lv_obj_set_style_border_width(wrapper, 0, LV_STATE_DEFAULT);
        lvgl::obj_set_style_bg_invisible(wrapper);

        bool hasSd = hal::usb::canRebootIntoMassStorageSdmmc();
        bool hasFlash = hal::usb::canRebootIntoMassStorageFlash();

        if (hasSd) {
            auto* button_sd = lv_button_create(wrapper);
            lvgl::obj_set_style_button_visible(button_sd);
            auto* label_sd = lv_label_create(button_sd);
            lvgl::obj_set_style_text_visible(label_sd);
            lv_label_set_text(label_sd, "Reboot as USB storage (SD)");
            lv_obj_add_event_cb(button_sd, onRebootMassStorageSdmmc, LV_EVENT_SHORT_CLICKED, nullptr);
        }

        if (hasFlash) {
            auto* button_flash = lv_button_create(wrapper);
            lvgl::obj_set_style_button_visible(button_flash);
            auto* label_flash = lv_label_create(button_flash);
            lvgl::obj_set_style_text_visible(label_flash);
            lv_label_set_text(label_flash, "Reboot as USB storage (Flash)");
            lv_obj_add_event_cb(button_flash, onRebootMassStorageFlash, LV_EVENT_SHORT_CLICKED, nullptr);
        }

        if (!hasSd && !hasFlash) {
            bool supported = hal::usb::isSupported();
            const char* message = supported ? "USB storage not available" : "USB driver not supported";
            auto* label = lv_label_create(wrapper);
            lvgl::obj_set_style_text_visible(label);
            lv_label_set_text(label, message);
        }
    }
};

extern const AppManifest manifest = {
    .appId = "UsbSettings",
    .appName = "USB",
    .appIcon = LV_SYMBOL_USB,
    .appCategory = Category::Settings,
    .createApp = create<UsbSettingsApp>
};

} // namespace

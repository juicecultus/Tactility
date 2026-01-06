#include <Tactility/app/appdetails/AppDetails.h>
#include <Tactility/app/AppRegistration.h>
#include <Tactility/lvgl/Color.h>
#include <Tactility/lvgl/Style.h>
#include <Tactility/service/loader/Loader.h>
#include <Tactility/lvgl/Toolbar.h>

#include <Tactility/Assets.h>

#include <lvgl.h>
#include <algorithm>

namespace tt::app::appsettings {

class AppSettingsApp final : public App {

    static void onAppPressed(lv_event_t* e) {
        const auto* manifest = static_cast<const AppManifest*>(lv_event_get_user_data(e));
        appdetails::start(manifest->appId);
    }

    static void createAppWidget(const std::shared_ptr<AppManifest>& manifest, lv_obj_t* list) {
        const void* icon = !manifest->appIcon.empty() ? manifest->appIcon.c_str() : TT_ASSETS_APP_ICON_FALLBACK;
        lv_obj_t* btn = lv_list_add_button(list, icon, manifest->appName.c_str());
        lvgl::obj_set_style_button_visible(btn);
        lv_obj_add_event_cb(btn, &onAppPressed, LV_EVENT_SHORT_CLICKED, manifest.get());
    }

public:

    void onShow(TT_UNUSED AppContext& app, lv_obj_t* parent) override {
        lv_obj_set_flex_flow(parent, LV_FLEX_FLOW_COLUMN);
        lv_obj_set_style_pad_row(parent, 0, LV_STATE_DEFAULT);

        auto* toolbar = lvgl::toolbar_create(parent, "External Apps");

        auto* list = lv_list_create(parent);
        lvgl::obj_set_style_list_visible(list);
        lv_obj_set_width(list, LV_PCT(100));
        lv_obj_set_flex_grow(list, 1);

        auto manifests = getAppManifests();
        std::ranges::sort(manifests, SortAppManifestByName);

        size_t app_count = 0;
        for (const auto& manifest: manifests) {
            if (manifest->appLocation.isExternal()) {
                app_count++;
                createAppWidget(manifest, list);
            }
        }

        if (app_count == 0) {
            auto* no_apps_label = lv_label_create(parent);
            lvgl::obj_set_style_text_visible(no_apps_label);
            lv_label_set_text(no_apps_label, "No apps installed");
            lv_obj_align(no_apps_label, LV_ALIGN_CENTER, 0, 0);
        }
    }
};

extern const AppManifest manifest = {
    .appId = "AppSettings",
    .appName = "Apps",
    .appCategory = Category::Settings,
    .createApp = create<AppSettingsApp>,
};

} // namespace

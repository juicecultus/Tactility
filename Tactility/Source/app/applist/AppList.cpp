#include <Tactility/app/AppRegistration.h>
#include <Tactility/lvgl/Color.h>
#include <Tactility/lvgl/Style.h>
#include <Tactility/service/loader/Loader.h>
#include <Tactility/lvgl/Toolbar.h>

#include <Tactility/Assets.h>

#include <lvgl.h>
#include <algorithm>

namespace tt::app::applist {

class AppListApp final : public App {

    static void onAppPressed(lv_event_t* e) {
        const auto* manifest = static_cast<const AppManifest*>(lv_event_get_user_data(e));
        start(manifest->appId);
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

        lvgl::toolbar_create(parent, app);

        auto* list = lv_list_create(parent);
        lvgl::obj_set_style_list_visible(list);
        lv_obj_set_width(list, LV_PCT(100));
        lv_obj_set_flex_grow(list, 1);

        auto manifests = getAppManifests();
        std::ranges::sort(manifests, SortAppManifestByName);

        for (const auto& manifest: manifests) {
            bool is_valid_category = (manifest->appCategory == Category::User) || (manifest->appCategory == Category::System);
            bool is_visible = (manifest->appFlags & AppManifest::Flags::Hidden) == 0u;
            if (is_valid_category && is_visible) {
                createAppWidget(manifest, list);
            }
        }
    }
};

extern const AppManifest manifest = {
    .appId = "AppList",
    .appName = "Apps",
    .appCategory = Category::System,
    .appFlags = AppManifest::Flags::Hidden,
    .createApp = create<AppListApp>,
};

} // namespace

#include <Tactility/lvgl/Lvgl.h>
#include <Tactility/lvgl/Toolbar.h>
#include <Tactility/service/epub/EpubReader.h>
#include <Tactility/app/epubreader/EpubReader.h>
#include <Tactility/app/selectiondialog/SelectionDialog.h>
#include <Tactility/app/AppContext.h>
#include <Tactility/StringUtils.h>
#include <Tactility/Log.h>

namespace tt::app::epubreader {

static const char* TAG = "EpubReaderApp";
static const char* EPUB_FILE_ARGUMENT = "file";

class EpubReaderApp final : public App {
    std::shared_ptr<service::epub::EpubReader> reader;
    lv_obj_t* content_label = nullptr;
    lv_obj_t* title_label = nullptr;
    int current_spine_index = 0;
    LaunchId toc_launch_id = 0;

    void loadChapter(int index) {
        if (!reader) return;
        const auto& spine = reader->getSpine();
        if (index < 0 || index >= (int)spine.size()) return;

        current_spine_index = index;
        std::string html = reader->readFile(spine[index].href);
        if (html.empty()) {
            lv_label_set_text(content_label, "Empty chapter or read error");
            return;
        }

        // Improved HTML tag stripping
        std::string plain_text;
        bool in_tag = false;
        for (size_t i = 0; i < html.length(); ++i) {
            char c = html[i];
            if (c == '<') in_tag = true;
            else if (c == '>') in_tag = false;
            else if (!in_tag) {
                if (c == '&') {
                    if (html.substr(i, 6) == "&nbsp;") { plain_text += ' '; i += 5; }
                    else if (html.substr(i, 4) == "&lt;") { plain_text += '<'; i += 3; }
                    else if (html.substr(i, 4) == "&gt;") { plain_text += '>'; i += 3; }
                    else if (html.substr(i, 5) == "&amp;") { plain_text += '&'; i += 4; }
                    else plain_text += c;
                } else {
                    plain_text += c;
                }
            }
        }
        lv_label_set_text(content_label, plain_text.c_str());
        
        // Update title in toolbar
        std::string chapter_title = "Chapter " + std::to_string(index + 1);
        for (const auto& toc_item : reader->getToc()) {
            if (toc_item.href == spine[index].href) {
                chapter_title = toc_item.title;
                break;
            }
        }
        if (title_label) lv_label_set_text(title_label, chapter_title.c_str());

        lv_obj_scroll_to_y(lv_obj_get_parent(content_label), 0, LV_ANIM_OFF);
    }

    static void onPrevPressed(lv_event_t* e) {
        auto* app = static_cast<EpubReaderApp*>(lv_event_get_user_data(e));
        app->loadChapter(app->current_spine_index - 1);
    }

    static void onNextPressed(lv_event_t* e) {
        auto* app = static_cast<EpubReaderApp*>(lv_event_get_user_data(e));
        app->loadChapter(app->current_spine_index + 1);
    }

    static void onTitlePressed(lv_event_t* e) {
        auto* app = static_cast<EpubReaderApp*>(lv_event_get_user_data(e));
        if (!app->reader) return;
        
        std::vector<std::string> titles;
        for (const auto& item : app->reader->getToc()) {
            titles.push_back(item.title);
        }
        if (!titles.empty()) {
            app->toc_launch_id = selectiondialog::start("Contents", titles);
        }
    }

    void onShow(AppContext& app, lv_obj_t* parent) override {
        auto wrapper = lv_obj_create(parent);
        lv_obj_set_size(wrapper, LV_PCT(100), LV_PCT(100));
        lv_obj_set_style_pad_all(wrapper, 0, 0);
        lv_obj_set_flex_flow(wrapper, LV_FLEX_FLOW_COLUMN);

        auto toolbar = lvgl::toolbar_create(wrapper, app);
        lvgl::toolbar_add_image_button_action(toolbar, LV_SYMBOL_PREV, &onPrevPressed, this);
        
        title_label = lv_label_create(toolbar);
        lv_obj_set_flex_grow(title_label, 1);
        lv_label_set_text(title_label, "EPUB Reader");
        lv_obj_set_style_text_align(title_label, LV_TEXT_ALIGN_CENTER, 0);
        lv_obj_add_flag(title_label, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_add_event_cb(title_label, &onTitlePressed, LV_EVENT_CLICKED, this);

        lvgl::toolbar_add_image_button_action(toolbar, LV_SYMBOL_NEXT, &onNextPressed, this);

        auto* scroll_container = lv_obj_create(wrapper);
        lv_obj_set_width(scroll_container, LV_PCT(100));
        lv_obj_set_flex_grow(scroll_container, 1);
        lv_obj_set_style_pad_all(scroll_container, 10, 0);
        lv_obj_set_style_border_width(scroll_container, 0, 0);

        content_label = lv_label_create(scroll_container);
        lv_obj_set_width(content_label, LV_PCT(100));
        lv_label_set_long_mode(content_label, LV_LABEL_LONG_WRAP);
        lv_label_set_text(content_label, "Loading...");

        std::shared_ptr<const Bundle> bundle = app.getParameters();
        std::string file_path;
        if (bundle && bundle->optString(EPUB_FILE_ARGUMENT, file_path)) {
            reader = service::epub::EpubReader::open(file_path);
            if (reader) {
                loadChapter(0);
                std::string title = reader->getMetadata("title");
                TT_LOG_I(TAG, "Opened EPUB: %s", title.c_str());
            } else {
                lv_label_set_text(content_label, "Failed to open EPUB");
            }
        } else {
            lv_label_set_text(content_label, "No file specified");
        }
    }

    void onResult(AppContext& appContext, LaunchId launchId, tt::app::Result result, std::unique_ptr<Bundle> bundle) override {
        if (launchId == toc_launch_id && result == tt::app::Result::Ok && bundle) {
            int32_t index = selectiondialog::getResultIndex(*bundle);
            if (index >= 0) {
                const auto& toc = reader->getToc();
                const auto& spine = reader->getSpine();
                // Find spine index for this TOC item
                for (size_t i = 0; i < spine.size(); ++i) {
                    if (spine[i].href == toc[index].href) {
                        loadChapter(i);
                        break;
                    }
                }
            }
        }
    }
};

extern const AppManifest manifest = {
    .appId = "EpubReader",
    .appName = "EPUB Reader",
    .appCategory = Category::User,
    .appFlags = AppManifest::Flags::None,
    .createApp = create<EpubReaderApp>
};

LaunchId start(const std::string& file) {
    auto parameters = std::make_shared<Bundle>();
    parameters->putString(EPUB_FILE_ARGUMENT, file);
    return app::start(manifest.appId, parameters);
}

} // namespace tt::app::epubreader

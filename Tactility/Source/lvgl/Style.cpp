#include "Tactility/lvgl/Color.h"
#include "Tactility/lvgl/Style.h"

namespace tt::lvgl {

void obj_set_style_bg_blacken(lv_obj_t* obj) {
    lv_obj_set_style_bg_color(obj, lv_color_background(), 0);
    lv_obj_set_style_border_color(obj, lv_color_background(), 0);
}

void obj_set_style_bg_invisible(lv_obj_t* obj) {
    lv_obj_set_style_bg_opa(obj, 0, 0);
    lv_obj_set_style_border_width(obj, 0, 0);
}

void obj_set_style_switch_visible(lv_obj_t* obj) {
    lv_obj_set_style_bg_color(obj, lv_color_background_darkest(), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(obj, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_border_width(obj, 1, LV_PART_MAIN);
    lv_obj_set_style_border_color(obj, lv_color_foreground(), LV_PART_MAIN);

    lv_obj_set_style_bg_color(obj, lv_color_foreground(), (lv_style_selector_t)LV_PART_INDICATOR | LV_STATE_CHECKED);
    lv_obj_set_style_bg_opa(obj, LV_OPA_COVER, (lv_style_selector_t)LV_PART_INDICATOR | LV_STATE_CHECKED);

    lv_obj_set_style_bg_color(obj, lv_color_foreground(), LV_PART_KNOB);
    lv_obj_set_style_bg_opa(obj, LV_OPA_COVER, LV_PART_KNOB);
    lv_obj_set_style_border_width(obj, 1, LV_PART_KNOB);
    lv_obj_set_style_border_color(obj, lv_color_foreground(), LV_PART_KNOB);
}

void obj_set_style_button_visible(lv_obj_t* obj) {
    lv_obj_set_style_bg_color(obj, lv_color_background_darkest(), LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(obj, LV_OPA_COVER, LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(obj, 1, LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(obj, lv_color_foreground(), LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(obj, 0, LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(obj, lv_color_foreground(), LV_STATE_DEFAULT);
}

void obj_set_style_list_visible(lv_obj_t* obj) {
    lv_obj_set_style_bg_color(obj, lv_color_background(), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(obj, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_text_color(obj, lv_color_foreground(), LV_PART_MAIN);
    lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN);
}

void obj_set_style_text_visible(lv_obj_t* obj) {
    lv_obj_set_style_text_color(obj, lv_color_foreground(), LV_STATE_DEFAULT);
}

void obj_set_style_no_padding(lv_obj_t* obj) {
    lv_obj_set_style_pad_all(obj, 0, 0);
    lv_obj_set_style_pad_gap(obj, 0, 0);
}

} // namespace

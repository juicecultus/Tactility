#pragma once

#include "../Device.h"

#include <lvgl.h>

#include <Tactility/CoreDefines.h>

namespace tt::hal::keyboard {

class Display;

class KeyboardDevice : public Device {

public:

    Type getType() const override { return Type::Keyboard; }

    virtual bool startLvgl(lv_display_t* display) = 0;
    virtual bool stopLvgl() = 0;

    /** @return true when the keyboard currently is physically attached */
    virtual bool isAttached() const = 0;

    virtual lv_indev_t* TT_NULLABLE getLvglIndev() = 0;
};

}

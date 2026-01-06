#pragma once

#include "../Device.h"

#include <lvgl.h>

#include <Tactility/CoreDefines.h>

namespace tt::hal::encoder {

class Display;

class EncoderDevice : public Device {

public:

    Type getType() const override { return Type::Encoder; }

    virtual bool startLvgl(lv_display_t* display) = 0;
    virtual bool stopLvgl() = 0;

    virtual lv_indev_t* TT_NULLABLE getLvglIndev() = 0;
};

}

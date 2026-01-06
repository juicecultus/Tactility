#pragma once

#include "Tactility/hal/touch/TouchDevice.h"
#include <Tactility/TactilityCore.h>

#include <Tactility/CoreDefines.h>

class SdlTouch final : public tt::hal::touch::TouchDevice {

    lv_indev_t* TT_NULLABLE handle = nullptr;

public:

    std::string getName() const override { return "SDL Mouse"; }

    std::string getDescription() const override { return "SDL mouse/touch pointer device"; }

    bool start() override { return true; }

    bool stop() override { tt_crash("Not supported"); }

    bool supportsLvgl() const override { return true; }

    bool startLvgl(lv_display_t* display) override {
        handle = lv_sdl_mouse_create();
        return handle != nullptr;
    }

    bool stopLvgl() override { tt_crash("Not supported"); }

    lv_indev_t* TT_NULLABLE getLvglIndev() override { return handle; }

    bool supportsTouchDriver() override { return false; }

    std::shared_ptr<tt::hal::touch::TouchDriver> TT_NULLABLE getTouchDriver() override { return nullptr; };
};


#pragma once

#include "SdlTouch.h"
#include <Tactility/hal/display/DisplayDevice.h>

#include <Tactility/CoreDefines.h>

/** Hack: variable comes from LvglTask.cpp */
extern lv_disp_t* displayHandle;

class SdlDisplay final : public tt::hal::display::DisplayDevice {

public:

    std::string getName() const override { return "SDL Display"; }
    std::string getDescription() const override { return ""; }

    bool start() override { return true; }
    bool stop() override { tt_crash("Not supported"); }

    bool supportsLvgl() const override { return true; }
    bool startLvgl() override { return displayHandle != nullptr; }
    bool stopLvgl() override { tt_crash("Not supported"); }
    lv_display_t* TT_NULLABLE getLvglDisplay() const override { return displayHandle; }

    std::shared_ptr<tt::hal::touch::TouchDevice> TT_NULLABLE getTouchDevice() override { return std::make_shared<SdlTouch>(); }

    bool supportsDisplayDriver() const override { return false; }
    std::shared_ptr<tt::hal::display::DisplayDriver> TT_NULLABLE getDisplayDriver() override { return nullptr; }
};

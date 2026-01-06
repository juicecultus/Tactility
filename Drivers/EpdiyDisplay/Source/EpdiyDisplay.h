#pragma once

#include <Tactility/hal/display/DisplayDevice.h>
#include <Tactility/Lock.h>
#include <epdiy.h>
#include <epd_highlevel.h>
#include <esp_lvgl_port_disp.h>

class EpdiyDisplay : public tt::hal::display::DisplayDevice {
public:
    struct Configuration {
        const EpdBoardDefinition* board;
        const EpdDisplay_t* displayType;
        int horizontalResolution;
        int verticalResolution;
        std::shared_ptr<tt::hal::touch::TouchDevice> touch;
    };

private:
    Configuration configuration;
    std::shared_ptr<tt::Lock> lock;
    lv_display_t* lvglDisplay = nullptr;
    void* TT_NULLABLE lvglBuf1 = nullptr;
    void* TT_NULLABLE lvglBuf2 = nullptr;
    uint32_t lvglBufSize = 0;
    EpdiyHighlevelState hl;
    bool epdInitialized = false;

public:
    EpdiyDisplay(Configuration configuration, std::shared_ptr<tt::Lock> lock)
        : configuration(std::move(configuration)), lock(lock) {}

    ~EpdiyDisplay() override;

    std::string getName() const override { return "EpdiyDisplay"; }
    std::string getDescription() const override { return "EPDiy E-Ink display driver"; }

    bool start() override;
    bool stop() override;

    bool supportsLvgl() const override { return true; }
    bool startLvgl() override;
    bool stopLvgl() override;
    lv_display_t* getLvglDisplay() const override { return lvglDisplay; }

    EpdiyHighlevelState& getHighlevelState() { return hl; }

    bool supportsDisplayDriver() const override { return false; }
    std::shared_ptr<tt::hal::touch::TouchDevice> TT_NULLABLE getTouchDevice() override { return configuration.touch; }
    std::shared_ptr<tt::hal::display::DisplayDriver> TT_NULLABLE getDisplayDriver() override { return nullptr; }
};

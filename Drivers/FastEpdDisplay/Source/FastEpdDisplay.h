#pragma once

#include <Tactility/Lock.h>
#include <Tactility/hal/display/DisplayDevice.h>
#include <Tactility/hal/touch/TouchDevice.h>

#include <FastEPD.h>
#include <lvgl.h>

 #include <vector>

class FastEpdDisplay final : public tt::hal::display::DisplayDevice {
public:
    struct Configuration final {
        int horizontalResolution;
        int verticalResolution;
        std::shared_ptr<tt::hal::touch::TouchDevice> touch;
        uint32_t busSpeedHz = 20000000;
        int rotationDegrees = 90;
        uint32_t periodicFullRefreshPartialsActive = 0;
        uint32_t periodicFullRefreshPartialsIdle = 0;
        int periodicFullRefreshClearMode = CLEAR_FAST;
        int transitionFullRefreshClearMode = CLEAR_SLOW;
        uint32_t transitionFullRefreshTimeoutMs = 3000;
        uint32_t periodicRefreshWarmupMs = 5000;
        uint32_t transitionMinFlushCount = 10;
    };

private:
    Configuration configuration;
    std::shared_ptr<tt::Lock> lock;

    lv_display_t* lvglDisplay = nullptr;
    void* TT_NULLABLE lvglBuf1 = nullptr;
    void* TT_NULLABLE lvglBuf2 = nullptr;
    uint32_t lvglBufSize = 0;

    FASTEPD epd;
    bool initialized = false;

    uint32_t partialCount = 0;
    uint32_t flushCountSinceTransition = 0;
    bool transitionRefreshPending = false;
    uint32_t lastFlushTick = 0;
    uint32_t transitionRequestTick = 0;

    bool hasSeenFullFrame = false;
    uint32_t hasSeenFullFrameTick = 0;

    int nativeWidth = 0;
    std::vector<uint8_t> touchedNativeColumns;
    uint32_t touchedNativeColumnCount = 0;

    static void flush_cb(lv_display_t* disp, const lv_area_t* area, uint8_t* px_map);

public:
    FastEpdDisplay(Configuration configuration, std::shared_ptr<tt::Lock> lock)
        : configuration(std::move(configuration)), lock(std::move(lock)) {}

    ~FastEpdDisplay() override;

    std::string getName() const override { return "FastEpdDisplay"; }
    std::string getDescription() const override { return "FastEPD (bitbank2) E-Ink display driver"; }

    bool start() override;
    bool stop() override;

    bool supportsLvgl() const override { return true; }
    bool startLvgl() override;
    bool stopLvgl() override;

    void requestRefreshHint(RefreshHint hint) override;

    lv_display_t* TT_NULLABLE getLvglDisplay() const override { return lvglDisplay; }

    bool supportsDisplayDriver() const override { return false; }
    std::shared_ptr<tt::hal::display::DisplayDriver> TT_NULLABLE getDisplayDriver() override { return nullptr; }

    std::shared_ptr<tt::hal::touch::TouchDevice> TT_NULLABLE getTouchDevice() override {
        return configuration.touch;
    }
};

#include "Display.h"
#include <Gt911Touch.h>
#include <EpdiyDisplay.h>
#include <Tactility/lvgl/LvglSync.h>

extern "C" {
    extern const EpdBoardDefinition paper_s3_board;
}

std::shared_ptr<tt::hal::touch::TouchDevice> createTouch() {
    auto configuration = std::make_unique<Gt911Touch::Configuration>(
        I2C_NUM_0,
        540,
        960,
        false, // swapXy
        false, // mirrorX
        false, // mirrorY
        GPIO_NUM_NC, // pinReset
        GPIO_NUM_NC  // pinInterrupt
    );

    auto touch = std::make_shared<Gt911Touch>(std::move(configuration));
    return std::reinterpret_pointer_cast<tt::hal::touch::TouchDevice>(touch);
}

std::shared_ptr<tt::hal::display::DisplayDevice> createDisplay() {
    EpdiyDisplay::Configuration configuration = {
        .board = &paper_s3_board,
        .displayType = &ED047TC2,
        .horizontalResolution = 540,
        .verticalResolution = 960,
        .touch = createTouch()
    };

    return std::make_shared<EpdiyDisplay>(configuration, tt::lvgl::getSyncLock());
}

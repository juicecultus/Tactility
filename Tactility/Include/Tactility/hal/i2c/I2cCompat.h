#pragma once

#ifdef ESP_PLATFORM

#include <esp_idf_version.h>
#include <hal/i2c_types.h>
#if ESP_IDF_VERSION >= ESP_IDF_VERSION_VAL(6, 0, 0)
#include <driver/i2c_types_legacy.h>
#include <driver/i2c_master.h>
#else
#include <driver/i2c.h>
#endif

#else

#include <cstdint>

enum i2c_port_t {
    I2C_NUM_0 = 0,
    I2C_NUM_1,
    LP_I2C_NUM_0,
    I2C_NUM_MAX,
};

enum i2c_mode_t {
    I2C_MODE_MASTER,
    I2C_MODE_MAX,
};

struct i2c_config_t {
    i2c_mode_t mode;
    int sda_io_num;
    int scl_io_num;
    bool sda_pullup_en;
    bool scl_pullup_en;
    union {
        struct {
            uint32_t clk_speed;
        } master;
    };
    uint32_t clk_flags;
};

#endif

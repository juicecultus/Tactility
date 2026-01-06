#include <esp_idf_version.h>
#if ESP_IDF_VERSION >= ESP_IDF_VERSION_VAL(5, 0, 0)
#include "esp_adc/adc_oneshot.h"
#include "esp_adc/adc_cali.h"
#include "esp_adc/adc_cali_scheme.h"
#else
#include "driver/adc.h"
#include "esp_adc_cal.h"
#endif
#include "epd_board.h"
#include "esp_log.h"

#if ESP_IDF_VERSION >= ESP_IDF_VERSION_VAL(5, 0, 0)
static adc_oneshot_unit_handle_t adc1_handle;
static adc_cali_handle_t adc1_cali_handle;
static bool do_calibration;
static const adc_channel_t channel = ADC_CHANNEL_7;
#else
static const adc1_channel_t channel = ADC1_CHANNEL_7;
static esp_adc_cal_characteristics_t adc_chars;
#endif

#define NUMBER_OF_SAMPLES 100

void epd_board_temperature_init_v2() {
#if ESP_IDF_VERSION >= ESP_IDF_VERSION_VAL(5, 0, 0)
    adc_oneshot_unit_init_cfg_t init_config1 = {
        .unit_id = ADC_UNIT_1,
        .clk_src = 0,
        .ulp_mode = ADC_ULP_MODE_DISABLE,
    };
    ESP_ERROR_CHECK(adc_oneshot_new_unit(&init_config1, &adc1_handle));

    adc_oneshot_chan_cfg_t config = {
        .atten = ADC_ATTEN_DB_12,
        .bitwidth = ADC_BITWIDTH_DEFAULT,
    };
    ESP_ERROR_CHECK(adc_oneshot_config_channel(adc1_handle, channel, &config));

    // Calibration
    adc_cali_scheme_ver_t scheme_mask = 0;
    esp_err_t ret = adc_cali_check_scheme(&scheme_mask);
    if (ret == ESP_OK) {
#if ADC_CALI_SCHEME_CURVE_FITTING_SUPPORTED
        if (scheme_mask & ADC_CALI_SCHEME_VER_CURVE_FITTING) {
            adc_cali_curve_fitting_config_t cali_config = {
                .unit_id = ADC_UNIT_1,
                .chan = channel,
                .atten = ADC_ATTEN_DB_12,
                .bitwidth = ADC_BITWIDTH_DEFAULT,
            };
            ret = adc_cali_create_scheme_curve_fitting(&cali_config, &adc1_cali_handle);
        }
#endif
#if ADC_CALI_SCHEME_LINE_FITTING_SUPPORTED
        if (ret != ESP_OK && (scheme_mask & ADC_CALI_SCHEME_VER_LINE_FITTING)) {
            adc_cali_line_fitting_config_t cali_config = {
                .unit_id = ADC_UNIT_1,
                .atten = ADC_ATTEN_DB_12,
                .bitwidth = ADC_BITWIDTH_DEFAULT,
            };
            ret = adc_cali_create_scheme_line_fitting(&cali_config, &adc1_cali_handle);
        }
#endif
    }
    if (ret == ESP_OK) {
        do_calibration = true;
    }
#else
    esp_adc_cal_value_t val_type
        = esp_adc_cal_characterize(ADC_UNIT_1, ADC_ATTEN_DB_6, ADC_WIDTH_BIT_12, 1100, &adc_chars);
    if (val_type == ESP_ADC_CAL_VAL_EFUSE_TP) {
        ESP_LOGI("epd_temperature", "Characterized using Two Point Value\n");
    } else if (val_type == ESP_ADC_CAL_VAL_EFUSE_VREF) {
        ESP_LOGI("esp_temperature", "Characterized using eFuse Vref\n");
    } else {
        ESP_LOGI("esp_temperature", "Characterized using Default Vref\n");
    }
    adc1_config_width(ADC_WIDTH_BIT_12);
    adc1_config_channel_atten(channel, ADC_ATTEN_DB_6);
#endif
}

float epd_board_ambient_temperature_v2() {
    uint32_t value = 0;
    for (int i = 0; i < NUMBER_OF_SAMPLES; i++) {
#if ESP_IDF_VERSION >= ESP_IDF_VERSION_VAL(5, 0, 0)
        int raw;
        adc_oneshot_read(adc1_handle, channel, &raw);
        value += raw;
#else
        value += adc1_get_raw(channel);
#endif
    }
    value /= NUMBER_OF_SAMPLES;
    // voltage in mV
#if ESP_IDF_VERSION >= ESP_IDF_VERSION_VAL(5, 0, 0)
    int voltage_mv = 0;
    if (do_calibration) {
        adc_cali_raw_to_voltage(adc1_cali_handle, value, &voltage_mv);
    } else {
        voltage_mv = value * 3300 / 4095;
    }
    float voltage = (float)voltage_mv;
#else
    float voltage = esp_adc_cal_raw_to_voltage(value, &adc_chars);
#endif
    return (voltage - 500.0) / 10.0;
}

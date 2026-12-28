#include "variables.h"

volatile SystemStatus_t      sys_state = SYSTEM_OFF;
volatile SystemMode_t        work_mode = AUTO_MODE;
volatile SettingsParameter_t setting_param = PARAM_THRESHOLD;
volatile SettingsStatus_t    settings_active = SETTINGS_OFF;

volatile uint16_t            adc_buf[3] = {0};
volatile uint16_t            light_percent = 0;
volatile uint16_t            light_threshold = 50;

volatile float               protect_angle = 45.0f;
volatile float               target_angle = 0.0f;
volatile float               current_angle = 0.0f;
volatile float               servo_speed_deg_per_ms = 0.30f;
volatile float               current_servo_speed_deg_per_ms = 0.0f;

volatile uint8_t             flag_100ms = 0;
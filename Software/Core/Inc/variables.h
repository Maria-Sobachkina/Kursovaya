#ifndef VARIABLES_H
#define VARIABLES_H

#include <stdint.h>

#define LONG_PRESS_MS           2000U   // Время удержания кнопки для долгого нажатия (2.0 с)
#define DEBOUNCE_MS             30U     // Минимальное время удержания кнопки для антидребезга (мс)
#define HYSTERESIS_PERCENT      5U      // Гистерезис по освещённости (нижний порог = порог - 5%)

#define MAXIMUM_ADC_VALUE       4095    // Максимальное значение, выдаваемое АЦП (12-бит)
#define MINIMUM_ADC_VALUE       0       // Минимальное значение, выдаваемое АЦП

#define THRESHOLD_MIN_PERCENT   30U     // Минимальный настраиваемый порог освещённости (%)
#define THRESHOLD_MAX_PERCENT   70U     // Максимальный настраиваемый порог освещённости (%)

#define POS_MIN_DEG             20.0f   // Минимальный угол прикрытия в защитном режиме (град)
#define POS_MAX_DEG             70.0f   // Максимальный угол прикрытия в защитном режиме (град)

#define SPEED_MIN_DEG_PER_MS    0.15f   // Минимальная скорость сервопривода (град/мс)
#define SPEED_MAX_DEG_PER_MS    0.55f   // Максимальная скорость сервопривода (град/мс)

#define SERVO_MIN_ANGLE_DEG     0.0f    // Минимальный рабочий угол сервопривода (град)
#define SERVO_MAX_ANGLE_DEG     90.0f   // Максимальный рабочий угол сервопривода (град)

// Структура для хранения текущего режима работы системы
typedef enum {
    AUTO_MODE       = 0U,
    MANUAL_MODE     = 1U,
    PROTECT_MODE    = 2U
} SystemMode_t;

// Структура для хранения текущего состояния питания системы
typedef enum {
    SYSTEM_OFF      = 0U,
    SYSTEM_ON       = 1U
} SystemStatus_t;

// Структура для хранения флага активности режима настроек
typedef enum {
    SETTINGS_OFF    = 0U,
    SETTINGS_ON     = 1U
} SettingsStatus_t;

// Структура для выбора изменяемого параметра в режиме настроек
typedef enum {
    PARAM_THRESHOLD = 0U,
    PARAM_POSITION  = 1U,
    PARAM_SPEED     = 2U
} SettingsParameter_t;

extern volatile SystemStatus_t      sys_state;              // Текущее состояние системы (вкл/выкл)
extern volatile SystemMode_t        work_mode;              // Текущий режим работы (Авто/Ручной/Защитный)
extern volatile SettingsStatus_t    settings_active;        // Флаг активности режима настройки
extern volatile SettingsParameter_t setting_param;          // Текущий выбираемый параметр настройки

extern volatile uint16_t            adc_buf[3];             // Буфер АЦП/DMA: [0] PA3 (LDR), [1] PC0 (Pot1), [2] PC3 (Pot2)
extern volatile uint16_t            light_percent;          // Текущая освещённость в процентах (0..100%)
extern volatile uint16_t            light_threshold;        // Настраиваемый порог освещённости (%)

extern volatile float               protect_angle;          // Угол прикрытия в защитном режиме (град)
extern volatile float               target_angle;           // Целевой угол поворота сервопривода (град)
extern volatile float               current_angle;          // Текущий сглаженный угол сервопривода (град)
extern volatile float               servo_speed_deg_per_ms; // Скорость движения сервопривода (град/мс)
extern volatile float               current_servo_speed_deg_per_ms; // Текущая скорость сервопривода (град/мс, 0 при остановке)

extern volatile uint8_t             flag_100ms;             // Флаг периодического шага главного цикла (100 мс)

#endif /* VARIABLES_H */
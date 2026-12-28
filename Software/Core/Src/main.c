#include "init.h"
#include "it_handlers.h"
#include "variables.h"

int main(void)
{
    // Порядок инициализации + TIM3 для ШИМ сервопривода
    RCC_Init();
    SysTick_Init();
    GPIO_Init();
    DMA_Init();
    ITR_Init();
    ADC_Init();
    TIM2_Init();
    TIM3_Init();

    // Начальное состояние светодиодов (система выключена — все выключены)
    GPIOB->BSRR = GPIO_BSRR_BR2 | GPIO_BSRR_BR5 | GPIO_BSRR_BR6 |
                  GPIO_BSRR_BR8 | GPIO_BSRR_BR9;

    while (1)
    {
        if (flag_100ms == 0U)
        {
            continue;
        }
        flag_100ms = 0U;

        if (sys_state == SYSTEM_OFF)
        {
            TIM3->CCR1 = 0U;
            continue;
        }

        uint16_t pot1_raw = adc_buf[1]; // PC0 — потенциометр 1 (ручной режим)
        uint16_t pot2_raw = adc_buf[2]; // PC3 — потенциометр 2 (изменение параметров)

        // Защита от выхода за верхнюю границу АЦП
        if (pot1_raw > MAXIMUM_ADC_VALUE) pot1_raw = MAXIMUM_ADC_VALUE;
        if (pot2_raw > MAXIMUM_ADC_VALUE) pot2_raw = MAXIMUM_ADC_VALUE;

        // Нижняя граница гистерезиса: порог - 5%
        uint16_t low_threshold = 0U;
        if (light_threshold > HYSTERESIS_PERCENT)
        {
            low_threshold = (uint16_t)(light_threshold - HYSTERESIS_PERCENT);
        }

        if (settings_active == SETTINGS_ON)
        {
            if (setting_param == PARAM_SPEED)
            {
                // Скорость применяется и сохраняется в любом режиме работы
                servo_speed_deg_per_ms = SPEED_MIN_DEG_PER_MS +
                    ((float)pot2_raw * (SPEED_MAX_DEG_PER_MS - SPEED_MIN_DEG_PER_MS)) / (float)MAXIMUM_ADC_VALUE;
            }
            else if (work_mode == PROTECT_MODE)
            {
                // Порог и положение применяются только в защитном режиме
                if (setting_param == PARAM_THRESHOLD)
                {
                    light_threshold = (uint16_t)(THRESHOLD_MIN_PERCENT +
                        ((uint32_t)pot2_raw * (THRESHOLD_MAX_PERCENT - THRESHOLD_MIN_PERCENT)) / MAXIMUM_ADC_VALUE);
                }
                else if (setting_param == PARAM_POSITION)
                {
                    protect_angle = POS_MIN_DEG +
                        ((float)pot2_raw * (POS_MAX_DEG - POS_MIN_DEG)) / (float)MAXIMUM_ADC_VALUE;
                    target_angle = protect_angle;
                }
            }
        }
        else if (work_mode == AUTO_MODE)
        {
            // Линейно от освещённости 0..100% -> 0..90° с мёртвой зоной по гистерезису
            static uint8_t ref_light_initialized = 0U;
            static uint16_t ref_light = 0U;

            if (ref_light_initialized == 0U)
            {
                ref_light = light_percent;
                ref_light_initialized = 1U;
            }

            int32_t diff_light = (int32_t)light_percent - (int32_t)ref_light;
            if (diff_light < 0) diff_light = -diff_light;

            if ((uint32_t)diff_light > HYSTERESIS_PERCENT)
            {
                target_angle = SERVO_MIN_ANGLE_DEG +
                    (((float)light_percent * (SERVO_MAX_ANGLE_DEG - SERVO_MIN_ANGLE_DEG)) / 100.0f);
                ref_light = light_percent;
            }
        }
        else if (work_mode == MANUAL_MODE)
        {
            target_angle = SERVO_MIN_ANGLE_DEG +
                (((float)pot1_raw * (SERVO_MAX_ANGLE_DEG - SERVO_MIN_ANGLE_DEG)) / (float)MAXIMUM_ADC_VALUE);
        }
        else if (work_mode == PROTECT_MODE)
        {
            // Защитный режим: при превышении порога -> protect_angle, при падении <= (порог - 5%) -> 0°
            if (light_percent >= light_threshold)
            {
                target_angle = protect_angle;
            }
            else if (light_percent <= low_threshold)
            {
                target_angle = SERVO_MIN_ANGLE_DEG;
            }
        }
    }
}
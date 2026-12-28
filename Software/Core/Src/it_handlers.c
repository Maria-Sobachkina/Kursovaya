#include "it_handlers.h"

// Калибровка импульса ШИМ (в мкс при шаге таймера 1 мкс)
#define SERVO_PULSE_MIN_US      1000U
#define SERVO_PULSE_SPAN_US     1000U
#define SERVO_MAX_ANGLE_DEG     90.0f

static volatile uint8_t  btn1_pressed = 0;
static volatile uint8_t  btn2_pressed = 0;
static volatile uint32_t btn1_hold_ms = 0;
static volatile uint32_t btn2_hold_ms = 0;
static volatile uint32_t ms_counter = 0;

void Update_Leds(void)
{
    GPIOB->BSRR = GPIO_BSRR_BR2 | GPIO_BSRR_BR5 | GPIO_BSRR_BR6 |
                  GPIO_BSRR_BR8 | GPIO_BSRR_BR9;

    if (sys_state == SYSTEM_OFF)
    {
        return;
    }

    GPIOB->BSRR = GPIO_BSRR_BS2;

    if (work_mode == AUTO_MODE)
    {
        GPIOB->BSRR = GPIO_BSRR_BS5;
    }
    else if (work_mode == MANUAL_MODE)
    {
        GPIOB->BSRR = GPIO_BSRR_BS6;
    }
    else if (work_mode == PROTECT_MODE)
    {
        GPIOB->BSRR = GPIO_BSRR_BS8;
    }

    if (settings_active == SETTINGS_ON)
    {
        GPIOB->BSRR = GPIO_BSRR_BS9;
    }
}

void EXTI0_IRQHandler(void)
{
    if (EXTI->PR & EXTI_PR_PR0)
    {
        EXTI->PR = EXTI_PR_PR0;

        if (READ_BIT(GPIOB->IDR, GPIO_IDR_ID0) != 0U)
        {
            btn1_pressed = 1;
            btn1_hold_ms = 0;
        }
        else
        {
            uint32_t held = btn1_hold_ms;
            btn1_pressed = 0;
            btn1_hold_ms = 0;

            if (held >= LONG_PRESS_MS)
            {
                if (sys_state == SYSTEM_ON)
                {
                    sys_state = SYSTEM_OFF;
                    settings_active = SETTINGS_OFF;
                    TIM3->CCR1 = 0;
                }
                else
                {
                    sys_state = SYSTEM_ON;
                }
                Update_Leds();
            }
            else if (held >= DEBOUNCE_MS)
            {
                if ((sys_state == SYSTEM_ON) && (settings_active == SETTINGS_OFF))
                {
                    if (work_mode == AUTO_MODE)
                    {
                        work_mode = MANUAL_MODE;
                    }
                    else if (work_mode == MANUAL_MODE)
                    {
                        work_mode = PROTECT_MODE;
                    }
                    else
                    {
                        work_mode = AUTO_MODE;
                    }
                    Update_Leds();
                }
            }
        }
    }
}

void EXTI1_IRQHandler(void)
{
    if (EXTI->PR & EXTI_PR_PR1)
    {
        EXTI->PR = EXTI_PR_PR1;

        if (READ_BIT(GPIOB->IDR, GPIO_IDR_ID1) != 0U)
        {
            btn2_pressed = 1;
            btn2_hold_ms = 0;
        }
        else
        {
            uint32_t held = btn2_hold_ms;
            btn2_pressed = 0;
            btn2_hold_ms = 0;

            if (sys_state == SYSTEM_ON)
            {
                if (held >= LONG_PRESS_MS)
                {
                    if (settings_active == SETTINGS_OFF)
                    {
                        settings_active = SETTINGS_ON;
                    }
                    else
                    {
                        settings_active = SETTINGS_OFF;
                    }
                    Update_Leds();
                }
                else if (held >= DEBOUNCE_MS)
                {
                    if (setting_param == PARAM_THRESHOLD)
                    {
                        setting_param = PARAM_POSITION;
                    }
                    else if (setting_param == PARAM_POSITION)
                    {
                        setting_param = PARAM_SPEED;
                    }
                    else
                    {
                        setting_param = PARAM_THRESHOLD;
                    }
                }
            }
        }
    }
}

void DMA2_Stream0_IRQHandler(void)
{
    if (READ_BIT(DMA2->LISR, DMA_LISR_TCIF0))
    {
        DMA2->LIFCR = DMA_LIFCR_CTCIF0;

        static uint32_t ldr_filt = 0;
        static uint32_t pot1_filt = 0;
        static uint32_t pot2_filt = 0;
        static uint8_t first_run = 1;

        uint16_t ldr_raw  = adc_buf[0]; // PA3 — фоторезистор
        uint16_t pot1_raw = adc_buf[1]; // PC0 — потенциометр 1
        uint16_t pot2_raw = adc_buf[2]; // PC3 — потенциометр 2

        if (first_run)
        {
            ldr_filt = ldr_raw;
            pot1_filt = pot1_raw;
            pot2_filt = pot2_raw;
            first_run = 0;
        }
        else
        {
            ldr_filt  = ldr_filt  - (ldr_filt  >> 4) + (ldr_raw  >> 4);
            pot1_filt = pot1_filt - (pot1_filt >> 4) + (pot1_raw >> 4);
            pot2_filt = pot2_filt - (pot2_filt >> 4) + (pot2_raw >> 4);
        }

        if (sys_state == SYSTEM_OFF)
        {
            return;
        }

        uint16_t raw_percent = (uint16_t)((ldr_filt * 100U) / MAXIMUM_ADC_VALUE);
        if (raw_percent > 100U)
        {
            raw_percent = 100U;
        }
        light_percent = (uint16_t)(100U - raw_percent);
    }
}

void TIM3_IRQHandler(void)
{
    if (READ_BIT(TIM3->SR, TIM_SR_UIF))
    {
        CLEAR_BIT(TIM3->SR, TIM_SR_UIF);

        if (sys_state == SYSTEM_OFF)
        {
            TIM3->CCR1 = 0;
            current_servo_speed_deg_per_ms = 0.0f;
            return;
        }

        const float dt_ms = 20.0f;
        float prev_angle = current_angle;
        float step = servo_speed_deg_per_ms * dt_ms;
        float diff = target_angle - current_angle;

        if (diff > step)
        {
            current_angle += step;
        }
        else if (diff < -step)
        {
            current_angle -= step;
        }
        else
        {
            current_angle = target_angle;
        }

        if (current_angle < 0.0f)                 current_angle = 0.0f;
        if (current_angle > SERVO_MAX_ANGLE_DEG)  current_angle = SERVO_MAX_ANGLE_DEG;

        current_servo_speed_deg_per_ms = (current_angle - prev_angle) / dt_ms;

        TIM3->CCR1 = SERVO_PULSE_MIN_US +
            (uint32_t)((current_angle * (float)SERVO_PULSE_SPAN_US) / SERVO_MAX_ANGLE_DEG);
    }
}

void SysTick_Handler(void)
{
    ms_counter++;
    if (ms_counter >= 100U)
    {
        ms_counter = 0;
        flag_100ms = 1;
    }

    if (btn1_pressed)
    {
        btn1_hold_ms++;
    }
    if (btn2_pressed)
    {
        btn2_hold_ms++;
    }
}
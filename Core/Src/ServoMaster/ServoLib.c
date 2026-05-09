#include "ServoLib.h"

#define SERVO_PWM_FREQ_HZ 50U
#define SERVO_MIN_PULSE_US 500U
#define SERVO_MAX_PULSE_US 2000U
#define SERVO_FRAME_US 20000U

static uint32_t Servo_GetTimerClock(TIM_HandleTypeDef *htim)
{
    RCC_ClkInitTypeDef clk_cfg;
    uint32_t flash_latency;
    uint32_t pclk;
    uint32_t apb_div;

    HAL_RCC_GetClockConfig(&clk_cfg, &flash_latency);

    if ((htim->Instance == TIM1)
#if defined(TIM8)
        || (htim->Instance == TIM8)
#endif
#if defined(TIM9)
        || (htim->Instance == TIM9)
#endif
#if defined(TIM10)
        || (htim->Instance == TIM10)
#endif
#if defined(TIM11)
        || (htim->Instance == TIM11)
#endif
    ) {
        pclk = HAL_RCC_GetPCLK2Freq();
        apb_div = clk_cfg.APB2CLKDivider;
    } else {
        pclk = HAL_RCC_GetPCLK1Freq();
        apb_div = clk_cfg.APB1CLKDivider;
    }

    if (apb_div == RCC_HCLK_DIV1) {
        return pclk;
    }

    return pclk * 2U;
}

static void Servo_Config50Hz(TIM_HandleTypeDef *htim)
{
    
    const uint32_t timer_clk = Servo_GetTimerClock(htim);
    const uint32_t target_hz = SERVO_PWM_FREQ_HZ;
    uint32_t total_counts;
    uint32_t prescaler_div;
    uint32_t period_counts;

    if (timer_clk == 0U) {
        return;
    }

    total_counts = (timer_clk + (target_hz / 2U)) / target_hz;
    if (total_counts == 0U) {
        total_counts = 1U;
    }

    prescaler_div = (total_counts + 65535U) / 65536U;
    if (prescaler_div == 0U) {
        prescaler_div = 1U;
    }

    period_counts = total_counts / prescaler_div;
    if (period_counts == 0U) {
        period_counts = 1U;
    }
    if (period_counts > 65536U) {
        period_counts = 65536U;
    }

htim->Init.Prescaler = (uint16_t)(prescaler_div - 1U);
htim->Init.Period = (uint16_t)(period_counts - 1U);

    __HAL_TIM_SET_PRESCALER(htim, (uint16_t)(prescaler_div - 1U));
    __HAL_TIM_SET_AUTORELOAD(htim, (uint16_t)(period_counts - 1U));

    __HAL_TIM_SET_COUNTER(htim, 0U);
    htim->Instance->EGR = TIM_EGR_UG;
     
}

void Servo_Init(Servo_HandleTypeDef *servo, TIM_HandleTypeDef *htim, uint32_t channel)
{
    servo->htim = htim;
    servo->channel = channel;
    servo->angle = 0;

    Servo_Config50Hz(servo->htim);

    HAL_TIM_PWM_Start(servo->htim, servo->channel);
}

void Servo_SetAngle(Servo_HandleTypeDef *servo, uint16_t angle){
     if (angle > 180) {
        angle = 180; // Limit to 180 degrees
    }
   angle=angle*240/180;
    {
        uint32_t arr = __HAL_TIM_GET_AUTORELOAD(servo->htim) + 1U;
        uint32_t pulse_us = SERVO_MIN_PULSE_US + ((uint32_t)angle * (SERVO_MAX_PULSE_US - SERVO_MIN_PULSE_US)) / 180U;
        uint32_t compare = (arr * pulse_us) / SERVO_FRAME_US;

        if (compare > arr) {
            compare = arr;
        }

        servo->angle = angle;
        __HAL_TIM_SET_COMPARE(servo->htim, servo->channel, (uint16_t)compare);
    }
}

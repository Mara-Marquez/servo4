#pragma once
#include "main.h"

typedef struct {
    TIM_HandleTypeDef *htim;
    uint32_t channel;
    uint16_t angle;
} Servo_HandleTypeDef;


void Servo_Init(Servo_HandleTypeDef *servo, TIM_HandleTypeDef *htim, uint32_t channel);

void Servo_SetAngle(Servo_HandleTypeDef *servo, uint16_t angle);
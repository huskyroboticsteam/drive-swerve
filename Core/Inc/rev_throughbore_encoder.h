#ifndef __REV_THROUGHBORE_ENCODER_H
#define __REV_THROUGHBORE_ENCODER_H

#include <stdint.h>
#include "stm32g4xx_hal.h"

#define QUADRATURE_COUNT 1

#define ABSOLUTE_ENCODER_MIN_DUTY 0.003884f
#define ABSOLUTE_ENCODER_MAX_DUTY 0.99806f

typedef struct {
    TIM_HandleTypeDef *htim; // Pointer to the timer handle
    int32_t position;        // Total accumulated position with overflow
    int16_t last_counter;   // Previous hardware counter value
    float last_time_read;
    float delta_time;
    int16_t delta_pos;
    float velocity;
} Quadrature_Encoder_t;

extern volatile Quadrature_Encoder_t *tim_list[QUADRATURE_COUNT];

typedef struct {
    TIM_HandleTypeDef *htim; // Pointer to the timer handle
} Absolute_Encoder_t;

// Absolute Encoder Functions
void Absolute_EncoderInit(Absolute_Encoder_t *enc, TIM_HandleTypeDef *htim);
float Absolute_Encoder_GetPosition(Absolute_Encoder_t *enc);

// Quadrature Encoder Functions
HAL_StatusTypeDef Quadrature_EncoderInit(Quadrature_Encoder_t *enc, TIM_HandleTypeDef *htim);
void Quadrature_EncoderUpdate(Quadrature_Encoder_t *enc);
int32_t Quadrature_GetPosition(Quadrature_Encoder_t *enc);
float Quadrature_GetVelocity(Quadrature_Encoder_t *enc);
void Quadrature_HAL_TIM_PeriodElapsedCallback(int index);

#endif // __REV_THROUGHBORE_ENCODER_H

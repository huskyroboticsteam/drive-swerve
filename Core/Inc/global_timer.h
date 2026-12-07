#ifndef GLOBAL_TIMER_H_
#define GLOBAL_TIMER_H_

#include <stdint.h>
#include "stm32g4xx_hal.h"

#define GLOBAL_TIM_PRESCALER (31)
#define GLOBAL_TIM_FREQUENCY (170000000.f / (GLOBAL_TIM_PRESCALER + 1))

// Start the global timer
void GlobalTimer_Init(TIM_HandleTypeDef *tim);

// Returns time in seconds
float GlobalTimer_GetTime(void);

// Should be ran in the isr on reset
void GlobalTimer_AddCycle(void);

extern volatile TIM_HandleTypeDef *GlobalTimer_tim;

#endif

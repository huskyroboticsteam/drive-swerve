#include "global_timer.h"

volatile TIM_HandleTypeDef *GlobalTimer_tim = NULL;
static uint64_t offset = 0;

// timer period should be 65535
void GlobalTimer_Init(TIM_HandleTypeDef *tim) {
    GlobalTimer_tim = tim;
    HAL_TIM_Base_Start_IT(tim);
}

float GlobalTimer_GetTime(void) {
    uint64_t tick = offset + __HAL_TIM_GET_COUNTER(GlobalTimer_tim);
    return tick * 1.f / GLOBAL_TIM_FREQUENCY;  
}

void GlobalTimer_AddCycle(void) {
    offset += 1 << 16;
}

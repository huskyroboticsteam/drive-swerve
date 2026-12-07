#ifndef __CURRENT_SENSE_H
#define __CURRENT_SENSE_H

#include <stdint.h>
#include "stm32g4xx_hal.h"
#include "motor_info.h"

#define PHASE_COUNT 3

#define R_SHUNT      0.001f // 1 mohm shunt resistor, might need to  revisit
#define CSA_GAIN     20.0f // might need to revisit along with shunt resistor
#define ADC_VREF     3.3f
#define ADC_MAX_CNT  4096.0f
#define A_PER_LSB  (ADC_VREF / ADC_MAX_CNT / (CSA_GAIN * R_SHUNT))


HAL_StatusTypeDef CurrentSense_Init(ADC_HandleTypeDef *hadc, MotorId_t id);
HAL_StatusTypeDef CurrentSense_Update(MotorId_t id);
const volatile float *CurrentSense_GetPhaseCurrents(MotorId_t id);

#endif // CURRENT_SENSE_H

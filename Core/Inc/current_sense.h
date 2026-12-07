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


<<<<<<< Updated upstream
typedef struct {
    ADC_HandleTypeDef *hadc; // NULL = slot unused
    uint16_t offset[PHASE_COUNT];
    volatile float phase_currents[PHASE_COUNT];
} ADC_CurrentSense_t;


HAL_StatusTypeDef CurrentSense_Init(ADC_HandleTypeDef *hadc);
<<<<<<< HEAD
HAL_StatusTypeDef CurrentSense_Get(ADC_HandleTypeDef *hadc);
=======
HAL_StatusTypeDef CurrentSense_Init(ADC_HandleTypeDef *hadc, MotorId_t id);
HAL_StatusTypeDef CurrentSense_Update(MotorId_t id);
const volatile float *CurrentSense_GetPhaseCurrents(MotorId_t id);
>>>>>>> Stashed changes
=======
HAL_StatusTypeDef CurrentSense_Update(ADC_HandleTypeDef *hadc);
const volatile float *CurrentSense_GetPhaseCurrents(ADC_HandleTypeDef *hadc);
>>>>>>> 73da1fc5cbbf13cf541d7b08591153602e430576

#endif // CURRENT_SENSE_H

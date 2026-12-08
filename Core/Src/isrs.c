#include "hall_encoders.h"
#include "commutation.h"
#include "rev_throughbore_encoder.h"
#include "drv8323.h"
#include "main.h"
#include "motor_control.h"
#include "motor_info.h"
#include "global_timer.h"
#include "foc.h"
#include <stdio.h>

static void ReadHall(size_t id) {
    HallState_t state = Hall_Update(id);
    if (MotorControl_states[id].mode == MOTOR_MODE_6STEP) {
        Commutation_UpdateGateDriver(id, state);
    }
}

void HAL_TIM_IC_CaptureCallback(TIM_HandleTypeDef *htim) {
    for (MotorId_t i = 0; i < MOTOR_COUNT; ++i) {
        if (htim == Hall_configs[i].timer1 || htim == Hall_configs[i].timer2) {
            ReadHall(i);
        }
    }
}

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim) {
    for (MotorId_t i = 0; i < MOTOR_COUNT; ++i) {
        if (htim == Foc_motors[i].gate_driver.c.tim) {
            if (MotorControl_states[i].mode == MOTOR_MODE_FOC) {
                Foc_motor_step(i);
            }
        }
    }
	for (size_t i = 0; i < QUADRATURE_COUNT; ++i) {
		if (htim == tim_list[i]->htim) {
			Quadrature_HAL_TIM_PeriodElapsedCallback(i);
		}
	}
    if (htim == GlobalTimer_tim) {
        GlobalTimer_AddCycle();
    }
}

void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin) {
    for (MotorId_t i = 0; i < MOTOR_COUNT; i++) {
        if (GPIO_Pin == Drv8323_configs[i].fault_pin) {
            MotorControl_Idle(i, gate_drivers[i]);
            uint16_t reg1 = Drv8323_GetRegister(i, DRV8323_REG_FAULT_STATUS_1);
            uint16_t reg2 = Drv8323_GetRegister(i, DRV8323_REG_FAULT_STATUS_2);
            uint8_t output[] = "(id: x) fault registers: xxxx xxxx\r\n";
            sprintf((char*)output, "(id: %d) fault registers: %04x %04x\r\n", i, reg1, reg2);
            HAL_UART_Transmit(&huart5, output, sizeof(output)-1, 100);
        }
    }
    for (MotorId_t i = 0; i < MOTOR_COUNT; ++i) {
        if (GPIO_Pin == Hall_configs[i].c_gpio_pin) {
            ReadHall(i);
        }
    }
}


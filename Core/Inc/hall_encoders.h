#ifndef __HALL_ENCODERS_H
#define __HALL_ENCODERS_H

#include <stdint.h>
#include "stm32g4xx_hal.h"
#include "motor_info.h"

// Tracks the most recent state of the hall encoder
typedef union {
    struct {
        uint8_t a : 1;
        uint8_t b : 1;
        uint8_t c : 1;
        uint8_t _padding : 5;
    };
    uint8_t state;
} HallState_t;

// Pinout information for a hall input
// First 2 gpios should be assigned to timer1 and timer2 respectively
// Third gpio should have exti interrupt set
typedef struct {
    TIM_HandleTypeDef *timer1; // interrupt on either of these triggers update
    uint32_t timer1_channel;
    TIM_HandleTypeDef *timer2;
    uint32_t timer2_channel;
    GPIO_TypeDef *a_gpio;
    uint16_t a_gpio_pin;
    GPIO_TypeDef *b_gpio;
    uint16_t b_gpio_pin;
    GPIO_TypeDef *c_gpio;
    uint16_t c_gpio_pin;
} HallConfig_t;

// hall order taken from Becca's code
// TODO: validate that these match the motors
static const int Hall_phases[] = {
    -1, // 0b000 -> illegal
    0,  // 0b001
    4,  // 0b010
    5,  // 0b011
    2,  // 0b100
    1,  // 0b101
    3,  // 0b110
    -1  // 0b111 -> illegal
};

// Contains the config for all of the hall
extern volatile HallConfig_t Hall_configs[MOTOR_COUNT];

// Initializes a hall encoder
// Should not have null entries in the config
// id should be in the range [0,  HALL_COUNT)
void Hall_Init(MotorId_t id, HallConfig_t config);

// Updates a hall encoder by reading GPIO
// id should be in the range [0, HALL_COUNT)
HallState_t Hall_Update(MotorId_t id);

// Returns the most recent velocity estimate (elec rev/s)
float Hall_VelocityEstimate(MotorId_t id);

// Interpolates the position based on last velocity estimate
// Result is in terms of electrical revolutions
float Hall_PositionEstimate(MotorId_t id);

#endif // __HALL_ENCODERS_H

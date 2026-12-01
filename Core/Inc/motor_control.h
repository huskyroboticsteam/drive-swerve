#ifndef __MOTOR_CONTROL_H
#define __MOTOR_CONTROL_H

#include <stdint.h>
#include <stddef.h>
#include "hall_encoders.h"
#include "drv8323.h"
#include "foc.h"
#include "pid.h"
#include "commutation.h"

#define MOTOR_ID_DRIVE 0
#define MOTOR_ID_SWERVE 1

#define MOTOR_COUNT 2

#define COMMUTATION_VELOCITY_FREQUENCY 1 // 1kHz
#define COMMUTATION_POSITION_FREQUENCY 2 // 500Hz

typedef struct {
    volatile enum {
        MOTOR_MODE_IDLE = 0,
        MOTOR_MODE_6STEP,
        MOTOR_MODE_FOC
    } mode;
    volatile enum {
        MOTOR_CONTROL_TORQUE,
        MOTOR_CONTROL_VELOCITY,
        MOTOR_CONTROL_POSITION
    } control_mode;
    // TODO: add some sort of encoder mode here
    uint32_t last_velocity_update;
    uint32_t last_position_update;
    PID_Controller_t commutation_velocity_pid;
    PID_Controller_t commutation_position_pid;
} MotorControl_State_t;

void MotorControl_Init(size_t id, HallConfig_t hall_config, Drv8323_t drv_config);

typedef struct {
    GateDriver_t gate_driver;
    float vel_kp, vel_ki, vel_kd;
    float vel_min, vel_max;
    float pos_kp, pos_ki, pos_kd;
} MotorControl_6Step_Config_t;

// Functions to change mode
void MotorControl_Idle(size_t id, GateDriver_t config);
void MotorControl_Foc(size_t id, FocMotor_Config_t config);
void MotorControl_6step(size_t id, MotorControl_6Step_Config_t config);

// Functions to change setpoints (automatically changes control mode)

// In 6step control, torque is actually duty cycle and should be between -1 and 1
void MotorControl_SetTorque(size_t id, float torque);
void MotorControl_SetVelocity(size_t id, float velocity);
void MotorControl_SetPosition(size_t id, float position);

// Should be ran in the main loop
void MotorControl_UpdateMotors();

extern MotorControl_State_t MotorControl_states[MOTOR_COUNT];

#endif

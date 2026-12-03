#ifndef __MOTOR_CONTROL_H
#define __MOTOR_CONTROL_H

#include <stdint.h>
#include <stddef.h>
#include "hall_encoders.h"
#include "drv8323.h"
#include "foc.h"
#include "pid.h"
#include "commutation.h"
#include "rev_throughbore_encoder.h"

#define MOTOR_ID_DRIVE 0
#define MOTOR_ID_SWERVE 1

#define MOTOR_COUNT 2

#define COMMUTATION_VELOCITY_FREQUENCY 0.001 // 1kHz
#define COMMUTATION_POSITION_FREQUENCY 0.002 // 500Hz

typedef struct {
    // This comes first for alignment reasons
    volatile union {
        Quadrature_Encoder_t *quadrature;
        Absolute_Encoder_t *absolute;
    } encoder;
    volatile enum {
        MOTOR_MODE_IDLE = 0,
        MOTOR_MODE_6STEP,
        MOTOR_MODE_FOC
    } mode;
    volatile enum {
        MOTOR_CONTROL_RAW,
        MOTOR_CONTROL_VELOCITY,
        MOTOR_CONTROL_POSITION
    } control_mode;
    volatile enum {
        MOTOR_ENCODER_HALL,
        MOTOR_ENCODER_QUADRATURE,
        MOTOR_ENCODER_ABSOLUTE
    } encoder_mode;
    float last_velocity_update;
    float last_position_update;
    PID_Controller_t commutation_velocity_pid;
    PID_Controller_t commutation_position_pid;
} MotorControl_State_t;

void MotorControl_Init(MotorId_t id, HallConfig_t hall_config, Drv8323_t drv_config);

typedef struct {
    GateDriver_t gate_driver;
    float vel_kp, vel_ki, vel_kd;
    float vel_min, vel_max;
    float pos_kp, pos_ki, pos_kd;
} MotorControl_6Step_Config_t;

// Functions to change mode
void MotorControl_Idle(MotorId_t id, GateDriver_t config);
void MotorControl_Foc(MotorId_t id, FocMotor_Config_t config);
void MotorControl_6step(MotorId_t id, MotorControl_6Step_Config_t config);

// Functions to change encoder
void MotorControl_SetEncoder_Hall(MotorId_t id); // the default
void MotorControl_SetEncoder_Quadrature(MotorId_t id, Quadrature_Encoder_t *enc);
void MotorControl_SetEncoder_Absolute(MotorId_t id, Absolute_Encoder_t *enc);

// Functions to change setpoints (automatically changes control mode)

// In 6step control, torque is actually duty cycle and should be between -1 and 1
void MotorControl_SetRaw(MotorId_t id, float torque);
void MotorControl_SetVelocity(MotorId_t id, float velocity);
void MotorControl_SetPosition(MotorId_t id, float position);

// Should be ran in the main loop
void MotorControl_UpdateMotors();

extern MotorControl_State_t MotorControl_states[MOTOR_COUNT];

#endif

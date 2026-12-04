#include "motor_control.h"
#include "global_timer.h"

MotorControl_State_t MotorControl_states[MOTOR_COUNT] = {0};

void MotorControl_Init(MotorId_t id, HallConfig_t hall_config, Drv8323_t drv_config) {
    Hall_Init(id, hall_config);
    Drv8323_Init(id, drv_config);

    MotorControl_states[id] = (MotorControl_State_t){
        .mode = MOTOR_MODE_IDLE,
        .control_mode = MOTOR_CONTROL_RAW
    };
}

void MotorControl_Idle(MotorId_t id, GateDriver_t config) {
    MotorControl_states[id].mode = MOTOR_MODE_IDLE;
    // Set state to hi-z
    Commutation_DrivePin(config.a, GATE_HIZ, 0);
    Commutation_DrivePin(config.b, GATE_HIZ, 0);
    Commutation_DrivePin(config.c, GATE_HIZ, 0);
}

void MotorControl_Foc(MotorId_t id, FocMotor_Config_t config) {
    Foc_motor_init(id, config);
    // Do this at end in case interrupts are poorly timed
    MotorControl_states[id].mode = MOTOR_MODE_FOC;
}

void MotorControl_6step(MotorId_t id, MotorControl_6Step_Config_t config) {
    PID_Init(&MotorControl_states[id].commutation_velocity_pid,
            config.vel_kp, config.vel_ki, config.vel_kd, 0, 1);
    PID_Init(&MotorControl_states[id].commutation_position_pid,
            config.pos_kp, config.vel_ki, config.vel_kd, config.vel_min, config.vel_max);

    Commutation_SetDuty(id, 0);
    Commutation_Init(id, config.gate_driver);

    // Read current hall state to initialize starting phase
    HallState_t state = Hall_Update(id);
    Commutation_UpdateGateDriver(id, state);
    // Do this update at the end in case interrupts are poorly timed
    MotorControl_states[id].mode = MOTOR_MODE_6STEP;
}

void MotorControl_SetEncoder_Hall(MotorId_t id) {
    MotorControl_states[id].encoder_mode = MOTOR_ENCODER_HALL;
}

void MotorControl_SetEncoder_Quadrature(MotorId_t id, Quadrature_Encoder_t *enc) {
    __disable_irq();
    MotorControl_states[id].encoder_mode = MOTOR_ENCODER_QUADRATURE;
    MotorControl_states[id].encoder.quadrature = enc;
    __enable_irq();
}

void MotorControl_SetEncoder_Absolute(MotorId_t id, Absolute_Encoder_t *enc) {
    __disable_irq();
    MotorControl_states[id].encoder_mode = MOTOR_ENCODER_ABSOLUTE;
    MotorControl_states[id].encoder.absolute = enc;
    __enable_irq();
}

void MotorControl_SetRaw(MotorId_t id, float raw) {
    MotorControl_states[id].control_mode = MOTOR_CONTROL_RAW;
    switch (MotorControl_states[id].mode) {
        case MOTOR_MODE_6STEP: // duty cycle
            // TODO: fix negative values
            if (raw > 1) {
                raw = 1;
            } else if (raw < 0) {
                raw = 0;
            }
            Commutation_SetDuty(id, raw);
            break;
        case MOTOR_MODE_FOC: // Iq
            // the disabling is needed in case we get really unlucky with interrupt timing
            Foc_motors[id].mode = FOC_DISABLED;
            Foc_motors[id].iq_pid.setpoint = raw;
            Foc_motors[id].mode = FOC_CURRENT;
            break;
        case MOTOR_MODE_IDLE:
            // do nothing
            break;
    }
}

static void MotorControl_UpdateMotorPosition(MotorId_t id) {
    // For now only uses hall
    float measured_position = Hall_PositionEstimate(id);
    float new_velocity = PID_Update(&MotorControl_states[id].commutation_position_pid, measured_position);
    MotorControl_states[id].commutation_velocity_pid.setpoint = new_velocity;
}

static void MotorControl_UpdateMotorVelocity(MotorId_t id) {
    // TODO: measure encoders
    float measured_velocity = Hall_VelocityEstimate(id);
    float duty = PID_Update(&MotorControl_states[id].commutation_velocity_pid, measured_velocity);
    Commutation_SetDuty(id, duty);
}

void MotorControl_SetVelocity(MotorId_t id, float velocity) {
    MotorControl_states[id].control_mode = MOTOR_CONTROL_VELOCITY;
    switch (MotorControl_states[id].mode) {
        case MOTOR_MODE_6STEP:
            MotorControl_states[id].commutation_velocity_pid.setpoint = velocity;
            MotorControl_UpdateMotorVelocity(id);
            float tick = GlobalTimer_GetTime();
            MotorControl_states[id].last_velocity_update = tick;
            break;
        case MOTOR_MODE_FOC:
            // the disabling is needed in case we get really unlucky with interrupt timing
            Foc_motors[id].mode = FOC_DISABLED;
            Foc_motors[id].velocity_pid.setpoint = velocity;
            Foc_motors[id].mode = FOC_VELOCITY;
            // force pid on next interrupt
            Foc_motors[id].velocity_pid_counter = 1;
            break;
        case MOTOR_MODE_IDLE:
            // do nothing
            break;
    }
}

void MotorControl_SetPosition(MotorId_t id, float position) {
    MotorControl_states[id].control_mode = MOTOR_CONTROL_POSITION;
    switch (MotorControl_states[id].mode) {
        case MOTOR_MODE_6STEP:
            MotorControl_states[id].commutation_position_pid.setpoint = position;
            MotorControl_UpdateMotorPosition(id);
            MotorControl_UpdateMotorVelocity(id);
            uint32_t tick = GlobalTimer_GetTime();
            MotorControl_states[id].last_velocity_update = tick;
            MotorControl_states[id].last_position_update = tick;
            break;
        case MOTOR_MODE_FOC:
            // the disabling is needed in case we get really unlucky with interrupt timing
            Foc_motors[id].mode = FOC_DISABLED;
            Foc_motors[id].position_pid.setpoint = position;
            Foc_motors[id].mode = FOC_POSITION;
            // force pid on next interrupt
            Foc_motors[id].position_pid_counter = 1;
            break;
        case MOTOR_MODE_IDLE:
            // do nothing
            break;
    }
}

void MotorControl_UpdateMotors() {
    float tick = GlobalTimer_GetTime();
    for (size_t i = 0; i < MOTOR_COUNT; ++i) {
        if (MotorControl_states[i].mode == MOTOR_MODE_6STEP) {
            switch (MotorControl_states[i].control_mode) {
                case MOTOR_CONTROL_POSITION: {
                    float next_pos_tick = MotorControl_states[i].last_position_update
                        + COMMUTATION_POSITION_FREQUENCY;
                    if (tick >= next_pos_tick) {
                        MotorControl_UpdateMotorPosition(i);
                        MotorControl_states[i].last_position_update = tick;
                    }
                }
                /* fallthrough */
                case MOTOR_CONTROL_VELOCITY: {
                    float next_vel_tick = MotorControl_states[i].last_velocity_update
                        + COMMUTATION_VELOCITY_FREQUENCY;
                    if (tick >= next_vel_tick) {
                        MotorControl_UpdateMotorVelocity(i);
                        MotorControl_states[i].last_velocity_update = tick;
                    }
                }
                /* fallthrough */
                case MOTOR_CONTROL_RAW:
                    break;
            }
        }
    }
}

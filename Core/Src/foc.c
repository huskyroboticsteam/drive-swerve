#include "foc.h"
#include "clarke_park_transforms.h"
#include "current_sense.h"
#include <math.h>

volatile FocMotor_t Foc_motors[MOTOR_COUNT] = {0};

void Foc_motor_init(MotorId_t id, FocMotor_Config_t config) {
    FocMotor_t result;
    PID_Init(&result.position_pid, config.position_kp, config.position_ki, config.position_kd,
            config.min_velocity, config.max_velocity);
    PID_Init(&result.velocity_pid, config.velocity_kp, config.velocity_ki, config.velocity_kd,
            config.min_iq, config.max_iq);
    PID_Init(&result.iq_pid, config.iq_kp, config.iq_ki, 0, -1, 1);
    PID_Init(&result.id_pid, config.id_kp, config.id_ki, 0, -1, 1);
    // Initialize setpoints to 0
    result.position_pid.setpoint = 0;
    result.velocity_pid.setpoint = 0;
    result.iq_pid.setpoint = 0;
    result.id_pid.setpoint = 0;
    // Start pid counters at 0 (force first iteration to do pid)
    result.velocity_pid_counter = 1;
    result.position_pid_counter = 1;

    CurrentSense_Init(config.current_sense, id);
    result.gate_driver = config.pwm_pins;
    result.mode = FOC_DISABLED;

    // Set state to hi-z
    Commutation_DrivePin(result.gate_driver.a, GATE_HIZ, 0);
    Commutation_DrivePin(result.gate_driver.b, GATE_HIZ, 0);
    Commutation_DrivePin(result.gate_driver.c, GATE_HIZ, 0);

    // Start pwm
    GateDriver_t gd = result.gate_driver;
    (gd.c.channel_n ? HAL_TIMEx_PWMN_Start : HAL_TIM_PWM_Start)(gd.c.tim, gd.c.tim_channel);
    (gd.b.channel_n ? HAL_TIMEx_PWMN_Start : HAL_TIM_PWM_Start)(gd.b.tim, gd.b.tim_channel);
    (gd.a.channel_n ? HAL_TIMEx_PWMN_Start : HAL_TIM_PWM_Start)(gd.a.tim, gd.a.tim_channel);
    Foc_motors[id] = result;
}

// note that NaN doesn't behave correctly here
static float clamp(float x, float low, float high) {
    if (x <= low) return low;
    if (x >= high) return high;
    return x;
}

void Foc_motor_step(MotorId_t id) {
    // note that volatile attribute is discarded here, which is fine in theory
    FocMotor_t *config = (FocMotor_t *)&Foc_motors[id];
    if (config->mode == FOC_DISABLED) {
        // Set state to hi-z
        Commutation_DrivePin(config->gate_driver.a, GATE_HIZ, 0);
        Commutation_DrivePin(config->gate_driver.b, GATE_HIZ, 0);
        Commutation_DrivePin(config->gate_driver.c, GATE_HIZ, 0);
        return;
    }
    // Current Sense
    float *currents = (float *)CurrentSense_GetPhaseCurrents(id);

    // For now only reads hall encoders
    float position_estimate = Hall_PositionEstimate(id); // electrical rev
    float velocity_estimate = Hall_VelocityEstimate(id); // electrical rev / s

    // Outer pid
    if (config->mode == FOC_POSITION && --config->position_pid_counter == 0) {
        config->position_pid_counter = FOC_POSITION_PID_FREQUENCY;
        float new_vel = PID_Update(&config->position_pid, position_estimate);
        config->velocity_pid.setpoint = new_vel;
    }
    if (config->mode >= FOC_VELOCITY && --config->velocity_pid_counter == 0) {
        config->velocity_pid_counter = FOC_VELOCITY_PID_FREQUENCY;
        float new_iq = PID_Update(&config->velocity_pid, velocity_estimate);
        config->iq_pid.setpoint = new_iq;
    }
    
    // Clarke + park
    position_estimate -= truncf(position_estimate); // remove integer component
    clarkeCurrents_t clarke = clarkeTransform(currents[0], currents[1], currents[2]);
    parkCurrents_t park = parkTransform(clarke.a, clarke.b, position_estimate * (2.0 * M_PI));

    // Iq + Id PI
    config->id_pid.setpoint = 0; // these are done to hopefully improve inlined behavior
    config->id_pid.Kd = 0; // derivative not needed
    config->iq_pid.Kd = 0;
    float d = PID_Update(&config->id_pid, park.d);
    float q = PID_Update(&config->iq_pid, park.q);

    // inverse park + clarke
    clarkeCurrents_t clarke_duties = inversePark(d, q, position_estimate);
    rawCurrents_t duties = inverseClarke(clarke_duties.a, clarke_duties.b);

    // spwm -> svpwm
    float v_max = duties.a > duties.b ? duties.a : duties.b;
    v_max = v_max > duties.c ? v_max : duties.c;
    float v_min = duties.a < duties.b ? duties.a : duties.b;
    v_min = v_min < duties.c ? v_min : duties.c;

    // svpwm zero point
    float v_offset = (v_min + v_max) / 2;
    duties.a -= v_offset;
    duties.b -= v_offset;
    duties.c -= v_offset;

    // pwm is center aligned and all are in phase
    duties.a = clamp(duties.a, 0, 0.95);
    duties.b = clamp(duties.b, 0, 0.95);
    duties.c = clamp(duties.c, 0, 0.95);
    Commutation_DrivePin(config->gate_driver.a, GATE_PWM, duties.a);
    Commutation_DrivePin(config->gate_driver.b, GATE_PWM, duties.b);
    Commutation_DrivePin(config->gate_driver.c, GATE_PWM, duties.c);
}

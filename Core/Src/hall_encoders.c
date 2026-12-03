#include "hall_encoders.h"
#include "global_timer.h"
#include <math.h>

volatile HallConfig_t Hall_configs[MOTOR_COUNT] = {0};
volatile float Hall_velocities[MOTOR_COUNT] = {0};
volatile uint8_t Hall_curr_phases[MOTOR_COUNT] = {0};
volatile float Hall_times[MOTOR_COUNT] = {0};

#define PHASE_TO_EREV (1./6.)

void Hall_Init(MotorId_t id, HallConfig_t config) {
    Hall_configs[id] = config;
    Hall_Update(id);
    Hall_velocities[id] = 0;
    HAL_TIM_IC_Start_IT(config.timer1, config.timer1_channel);
    HAL_TIM_IC_Start_IT(config.timer2, config.timer2_channel);
}

// Ideally measure actual position of hall sensors instead of using 60 deg idealization
HallState_t Hall_Update(MotorId_t id) {
    float new_time = GlobalTimer_GetTime();
    HallConfig_t config = Hall_configs[id];
    HallState_t result = {0};
    result.a = HAL_GPIO_ReadPin(config.a_gpio, config.a_gpio_pin) == GPIO_PIN_SET;
    result.b = HAL_GPIO_ReadPin(config.b_gpio, config.b_gpio_pin) == GPIO_PIN_SET;
    result.c = HAL_GPIO_ReadPin(config.c_gpio, config.c_gpio_pin) == GPIO_PIN_SET;
    int new_phase = Hall_phases[result.state];
    if (new_phase < 0) {
        // Don't update anything... illegal phase
        return result;
    }

    int delta_phase = new_phase - Hall_curr_phases[id];
    // handle wraparound
    if (delta_phase > 3) {
        delta_phase -= 6;
    } else if (delta_phase < -3) {
        delta_phase += 6;
    }

    float delta_time = new_time - Hall_times[id];
    Hall_curr_phases[id] = new_phase;
    Hall_velocities[id] = delta_phase / delta_time;
    Hall_times[id] = new_time;
    return result;
}

float Hall_VelocityEstimate(MotorId_t id) {
    return Hall_velocities[id] * PHASE_TO_EREV;
}

// TODO: upgrade to PI based estimation
float Hall_PositionEstimate(MotorId_t id) {
    // Atomic fuckery to ensure that we actually get the correct value
    // Problem case here is if an interrupt fires triggering Hall_Update mid read
    // Nothing is multithreaded but interrupts are always possible
    // For this to work, hall updates must have higher interrupt priority than foc
    int failure;
    uint8_t phase;
    float velocity;
    float old_time;
    do {
        // everything here is volatile so compiler won't illegally reorder
        phase = __LDREXB(&Hall_curr_phases[id]);
        velocity = Hall_velocities[id];
        old_time = Hall_times[id];
        // returns 1 if phase was written too during the gap here
        failure = __STREXB(phase, &Hall_curr_phases[id]);
    } while (failure);
    // if the velocity is really low, don't try to extrapolate
    if (fabsf(velocity) < 1) {
        return phase * PHASE_TO_EREV;
    }
    // velocity is in phase / sec
    // get elapsed time
    float new_time = GlobalTimer_GetTime();
    float delta_phase = (new_time - old_time) * velocity;
    // we get an interrupt every tick so we should never estimate more than 1 sector ahead
    if (delta_phase > 1) {
        delta_phase = 1;
    } else if (delta_phase < -1) {
        delta_phase = -1;
    }
    // 0.5 offset might be needed here? depends on 
    float new_phase = delta_phase + phase;
    return new_phase * PHASE_TO_EREV;
}

#include "rev_throughbore_encoder.h"
#include "global_timer.h"

// Absolute Encoder Constants

volatile Quadrature_Encoder_t *tim_list[QUADRATURE_COUNT] = {0};

static const int16_t RISING_EDGE_CHANNEL = TIM_CHANNEL_1;
static const int16_t FALLING_EDGE_CHANNEL = TIM_CHANNEL_2;

HAL_StatusTypeDef Quadrature_EncoderInit(Quadrature_Encoder_t *enc, TIM_HandleTypeDef *htim) {
	HAL_StatusTypeDef status = HAL_TIM_Encoder_Start(htim, TIM_CHANNEL_ALL);
	if (status  != HAL_OK) return status;

    enc->htim = htim;
    enc->position = 0; // change to PWM position?
    enc->last_counter = __HAL_TIM_GET_COUNTER(htim); // TODO: Calibrate with absolute encoder as reference
    enc->last_time_read = 0;
    enc->velocity = 0.0f;
    // Start the Encoder interface in HAL

    tim_list[0] = enc;
    return status;
}

// Call this more than once every 4 rotations
void Quadrature_EncoderUpdate(Quadrature_Encoder_t *enc) {

    // Get the current hardware counter value (16-bit for general-purpose timers such as TIM4)
	float current_time = GlobalTimer_GetTime(); // Gets time in seconds, might be replaced with a fixed call rate
    int16_t current_counter = __HAL_TIM_GET_COUNTER(enc->htim);

    int16_t delta_pos = (int16_t)(current_counter - enc->last_counter); // Wraps correctly, from uint16 counter to int16 signed position
    enc->last_counter = current_counter;

    // Accumulate into a 32-bit int
    enc->position += delta_pos;

    float delta_time = current_time - enc->last_time_read;

    // Save current counter for the next update
    enc->last_time_read = current_time;
    enc->delta_time = delta_time;
    enc->delta_pos = delta_pos;
}

float Quadrature_GetVelocity(Quadrature_Encoder_t *enc) {
	float velocity = (float) (enc->delta_pos) / (float) (enc->delta_time);
	return velocity; // Returns velocity in ticks per second
}


int32_t Quadrature_GetPosition(Quadrature_Encoder_t *enc) {
	 return enc->position;
}

void Absolute_EncoderInit(Absolute_Encoder_t *enc, TIM_HandleTypeDef *htim) {
    enc->htim = htim; // Should be TIM5
    HAL_TIM_IC_Start(enc->htim, RISING_EDGE_CHANNEL); // total period (rising edge) channel
    HAL_TIM_IC_Start(enc->htim, FALLING_EDGE_CHANNEL); // on time
}

// Call this more than once every 4 rotations, returns angle in degrees
float Absolute_Encoder_GetPosition(Absolute_Encoder_t *enc) {

	int32_t period = HAL_TIM_ReadCapturedValue(enc->htim, RISING_EDGE_CHANNEL);
	int32_t pulse = HAL_TIM_ReadCapturedValue(enc->htim, FALLING_EDGE_CHANNEL);

	float duty = ((float)pulse )/ (float)period;
    return 360.0f * (duty-ABSOLUTE_ENCODER_MIN_DUTY)/(ABSOLUTE_ENCODER_MAX_DUTY - ABSOLUTE_ENCODER_MIN_DUTY);
}

void Quadrature_HAL_TIM_PeriodElapsedCallback(int index) {
	Quadrature_Encoder_t *tim = (Quadrature_Encoder_t *)tim_list[index];
	Quadrature_EncoderUpdate(tim);
	float current_velocity = Quadrature_GetVelocity(tim);
	tim->velocity = current_velocity;
}

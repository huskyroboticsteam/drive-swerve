#include "current_sense.h"
#include "motor_info.h"

// Current sense structure declared here for encapsulation
typedef struct {
    ADC_HandleTypeDef *hadc; // NULL = slot unused
    uint16_t offset[PHASE_COUNT];
    volatile float phase_currents[PHASE_COUNT];
} ADC_CurrentSense_t;

static ADC_CurrentSense_t cs_table[MOTOR_COUNT] = {0};

<<<<<<< Updated upstream
static ADC_CurrentSense_t *find(const ADC_HandleTypeDef *hadc) {
    for (uint32_t i = 0; i < MOTOR_COUNT; i++) {
        if (cs_table[i].hadc == hadc) return &cs_table[i];
    }
    return NULL;
}

static HAL_StatusTypeDef read_raw(ADC_HandleTypeDef *hadc, uint16_t raw[3]) {
    if (HAL_ADCEx_InjectedStart(hadc) != HAL_OK) return HAL_ERROR;
    if (HAL_ADCEx_InjectedPollForConversion(hadc, 2) != HAL_OK) return HAL_TIMEOUT;
=======
static HAL_StatusTypeDef read_raw(ADC_HandleTypeDef *hadc, uint16_t raw[PHASE_COUNT]) {
    HAL_StatusTypeDef status = HAL_ADCEx_InjectedStart(hadc); // Keeps HAL_BUSY Error if present
    if (status  != HAL_OK) return status;
    status = HAL_ADCEx_InjectedPollForConversion(hadc, 2); // Keeps HAL_TIMEOUT Error if present
    if (status != HAL_OK) return status;
>>>>>>> Stashed changes

    raw[0] = (uint16_t)HAL_ADCEx_InjectedGetValue(hadc, ADC_INJECTED_RANK_1);
    raw[1] = (uint16_t)HAL_ADCEx_InjectedGetValue(hadc, ADC_INJECTED_RANK_2);
    raw[2] = (uint16_t)HAL_ADCEx_InjectedGetValue(hadc, ADC_INJECTED_RANK_3);
    return HAL_OK;
}

// Registers hadc in table, calibrates ADC, measures offsets
// Call once per ADC after MX_ADCx_Init(), with driver's gates disabled
HAL_StatusTypeDef CurrentSense_Init(ADC_HandleTypeDef *hadc, MotorId_t id) {

	if (id >= MOTOR_COUNT) return HAL_ERROR;
	if (hadc == NULL) return HAL_ERROR;
	if (cs_table[id].hadc != NULL) return HAL_ERROR; // already registered

	ADC_CurrentSense_t *cs = &cs_table[id];
	if (cs == NULL) return HAL_ERROR;

	uint32_t acc[PHASE_COUNT] = { 0 };
	uint16_t raw[PHASE_COUNT];

<<<<<<< HEAD
<<<<<<< Updated upstream
	if (HAL_ADCEx_Calibration_Start(&hadc1, ADC_SINGLE_ENDED) != HAL_OK) return HAL_ERROR;
=======
	HAL_StatusTypeDef status = HAL_ADCEx_Calibration_Start(hadc, ADC_SINGLE_ENDED);
	if (status != HAL_OK) return status;
>>>>>>> Stashed changes
=======
	if (HAL_ADCEx_Calibration_Start(hadc, ADC_SINGLE_ENDED) != HAL_OK) return HAL_ERROR;
>>>>>>> 73da1fc5cbbf13cf541d7b08591153602e430576

	for (int n = 0; n < 64; n++) {
		if (read_raw(hadc, raw) != HAL_OK) return HAL_ERROR;
		for (int i = 0; i < PHASE_COUNT; i++) acc[i] += raw[i];
	}
	for (int i = 0; i < PHASE_COUNT; i++) {
		cs->offset[i] = (uint16_t)(acc[i] / 64u);
		cs->phase_currents[i] = 0.0f;
	}
	cs->hadc = hadc;

	return HAL_OK;
}

HAL_StatusTypeDef CurrentSense_Update(MotorId_t id) {

	if (id >= MOTOR_COUNT) return HAL_ERROR;

	if (cs_table[id].hadc == NULL) return HAL_ERROR; // Not initialized
	ADC_CurrentSense_t *cs = &cs_table[id];

	uint16_t raw[PHASE_COUNT];
	HAL_StatusTypeDef st = read_raw(cs->hadc, raw);
	if (st != HAL_OK) return st;

	for (int i = 0; i < PHASE_COUNT; i++)
		cs->phase_currents[i] = (float)((int32_t)cs->offset[i] - (int32_t)raw[i]) * A_PER_LSB;
	return HAL_OK;
}

// Latest updated currents for A, B, and C
<<<<<<< HEAD
<<<<<<< Updated upstream
float CurrentSense_GetPhaseCurrents(ADC_HandleTypeDef *hadc) {

	if (hadc == NULL) return NULL;
	ADC_CurrentSense_t *cs = find(hadc);
=======
const volatile float *CurrentSense_GetPhaseCurrents(MotorId_t id) {

	if (id >= MOTOR_COUNT || cs_table[id].hadc == NULL) return NULL;
	ADC_CurrentSense_t *cs = &cs_table[id];
>>>>>>> Stashed changes
	return (cs != NULL) ? cs->phase_currents : NULL;
=======
const volatile float *CurrentSense_GetPhaseCurrents(ADC_HandleTypeDef *hadc) {

	if (hadc == NULL) return NULL;
	ADC_CurrentSense_t *cs = find(hadc);
	return (cs != NULL) ? cs -> phase_currents : NULL;
>>>>>>> 73da1fc5cbbf13cf541d7b08591153602e430576
}



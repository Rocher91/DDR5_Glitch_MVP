/*
 * bitbang.h
 *
 *  Created on: Dec 15, 2026
 *      Author: Xavi
 */

#ifndef INC_BITBANG_H_
#define INC_BITBANG_H_

#include "main.h"
#include <stdint.h>
/* System clock configuration */
#define BB_CPU_FREQ_HZ       250000000UL
#define BB_CYCLE_NS          4U

/* I2C protocol timing */
#define BB_I2C_DELAY_NS    10000U

#define BB_I2C_OK             0U
#define BB_I2C_ERR_ADDR_W     1U
#define BB_I2C_ERR_REG        2U
#define BB_I2C_ERR_ADDR_R     3U
#define BB_I2C_ERR_DATA    4U
#define BB_I2C_ERR_PARAM 5U

uint8_t BB_I2C_ReadRegs(
   uint8_t address,
   uint8_t reg,
   uint8_t *data,
   uint16_t length);

uint8_t BB_I2C_WriteReg(
    uint8_t address,
    uint8_t reg,
    uint8_t data);

uint8_t BB_I2C_ReadReg(
    uint8_t address,
    uint8_t reg,
    uint8_t *data);

/* I2C protocol functions */
void BB_I2C_Start(void);
void BB_I2C_Stop(void);

void BB_I2C_WriteBit(uint8_t bit);
uint8_t BB_I2C_ReadBit(void);

/* Initialization */
void BB_Init(void);

/* Timing control */
static inline void BB_DelayCycles(uint32_t cycles)
{
    uint32_t start = DWT->CYCCNT;

    while ((uint32_t)(DWT->CYCCNT - start) < cycles)
    {
        __NOP();
    }
}

static inline void BB_DelayNs(uint32_t ns)
{
    BB_DelayCycles((ns + BB_CYCLE_NS - 1U)
                   / BB_CYCLE_NS);
}


/* HSCL control */

static inline void HSCL_Set(void)
{
    LL_GPIO_SetOutputPin(HSCL_GPIO_Port, HSCL_Pin);
}

static inline void HSCL_Clear(void)
{
    LL_GPIO_ResetOutputPin(HSCL_GPIO_Port, HSCL_Pin);
}


static inline void HSCL_High(void)
{
    LL_GPIO_SetOutputPin(GPIOB, HSCL_Pin);
    LL_GPIO_SetPinMode(GPIOB, HSCL_Pin, LL_GPIO_MODE_OUTPUT);
}

static inline void HSCL_Low(void)
{
    LL_GPIO_ResetOutputPin(GPIOB, HSCL_Pin);
    LL_GPIO_SetPinMode(GPIOB, HSCL_Pin, LL_GPIO_MODE_OUTPUT);
}

static inline void HSCL_HighZ(void)
{
    LL_GPIO_SetPinMode(GPIOB, HSCL_Pin, LL_GPIO_MODE_INPUT);
}

static inline uint8_t HSCL_Read(void)
{
    return LL_GPIO_IsInputPinSet(GPIOB, HSCL_Pin);
}

/* HSDA control */

static inline void HSDA_Set(void)
{
    LL_GPIO_SetOutputPin(HSDA_GPIO_Port, HSDA_Pin);
}

static inline void HSDA_Clear(void)
{
    LL_GPIO_ResetOutputPin(HSDA_GPIO_Port, HSDA_Pin);
}

static inline void HSDA_High(void)
{
    LL_GPIO_SetOutputPin(GPIOB, HSDA_Pin);
    LL_GPIO_SetPinMode(GPIOB, HSDA_Pin, LL_GPIO_MODE_OUTPUT);
}

static inline void HSDA_Low(void)
{
    LL_GPIO_ResetOutputPin(GPIOB, HSDA_Pin);
    LL_GPIO_SetPinMode(GPIOB, HSDA_Pin, LL_GPIO_MODE_OUTPUT);
}

static inline void HSDA_HighZ(void)
{
    LL_GPIO_SetPinMode(GPIOB, HSDA_Pin, LL_GPIO_MODE_INPUT);
}

static inline uint8_t HSDA_Read(void)
{
    return LL_GPIO_IsInputPinSet(GPIOB, HSDA_Pin);
}

uint8_t BB_I2C_WriteByte(uint8_t data);
uint8_t BB_I2C_ReadByte(uint8_t ack);
void BB_I2C_RepeatedStart(void);

uint8_t BB_I2C_WriteRegs(
   uint8_t address,
   uint8_t reg,
   const uint8_t *data,
   uint16_t length);

#endif /* INC_BITBANG_H_ */

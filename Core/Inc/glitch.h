/*
 * glitch.h
 *
 *  Created on: Dec 17, 2026
 *      Author: xavier.rocher
 */

#ifndef INC_GLITCH_H_
#define INC_GLITCH_H_

#include "main.h"
#include <stdint.h>
/* GPIO configuration */
#define GLITCH_PORT          GPIOE
#define GLITCH_TRIGGER_MASK  (1UL << 10U)
#define GLITCH_MUX_MASK      (1UL << 11U)
#define GLITCH_WIDTH_SHIFT   12U
#define GLITCH_WIDTH_MASK    (0x0FUL << GLITCH_WIDTH_SHIFT)
#define GLITCH_ALL_MASK      (GLITCH_WIDTH_MASK   | \
                             GLITCH_TRIGGER_MASK | \
                             GLITCH_MUX_MASK)
/* Pulse width limits */
#define GLITCH_WIDTH_MIN_NS  0U
#define GLITCH_WIDTH_MAX_NS  15U
#define GLITCH_MUX_BYPASS    0U
#define GLITCH_MUX_PULSE     1U
#define GLITCH_DELAY_MAX_NS 1000U



typedef enum
{
   GLITCH_EDGE_RISING  = 0U,
   GLITCH_EDGE_FALLING = 1U
} GLITCH_Edge_t;

typedef struct
{
   uint8_t enabled;
   uint8_t width_ns;
   uint32_t target_bit;
   uint32_t delay_ns;
   GLITCH_Edge_t edge;
} GLITCH_Config_t;

typedef struct
{
   uint32_t bit_counter;
   uint8_t fired;
   uint8_t active;
} GLITCH_State_t;

/* Public API */
void GLITCH_Init(void);
uint8_t GLITCH_SetWidth(uint8_t width);
uint8_t GLITCH_SetMux(uint8_t selection);

/* Trigger configuration */
#define GLITCH_TRIGGER_PULSE_NS  1000U
/* Trigger API */
void GLITCH_TriggerHigh(void);
void GLITCH_TriggerLow(void);
void GLITCH_Trigger(void);
uint8_t GLITCH_Configure(
const GLITCH_Config_t *config);
void GLITCH_BeginTransaction(void);
void GLITCH_EndTransaction(void);
void GLITCH_CountBit(void);
uint32_t GLITCH_GetBitCounter(void);
uint8_t GLITCH_HasFired(void);
uint8_t GLITCH_IsActive(void);
uint8_t GLITCH_IsTargetBit(void);
uint8_t GLITCH_TryTrigger(void);
uint8_t GLITCH_IsTargetEdge(GLITCH_Edge_t edge);
uint8_t GLITCH_OnClockEdge(GLITCH_Edge_t edge);


#endif /* INC_GLITCH_H_ */

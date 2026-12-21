/*
 * glitch.c
 *
 *  Created on: Dec 17, 2026
 *      Author: xavier.rocher
 */

#include "glitch.h"
#include "bitbang.h"
#include <stddef.h>

static GLITCH_Config_t glitch_config = {0};
static GLITCH_State_t glitch_state = {0};


void GLITCH_Init(void)
{
   /* Safe initial state:
    * WIDTH   = 0
    * TRIGGER = 0
    * MUX     = 0 (passthrough)
    */
   GLITCH_PORT->BSRR = (GLITCH_ALL_MASK << 16U);
   glitch_state.active = 0U;
}

uint8_t GLITCH_SetWidth(uint8_t width)
{
   uint32_t set_mask;
   uint32_t reset_mask;
   /* Validate pulse width */
   if (width > GLITCH_WIDTH_MAX_NS)
   {
       return 1U;
   }
   /* Calculate GPIO set and reset masks */
   set_mask = (uint32_t)width << GLITCH_WIDTH_SHIFT;
   reset_mask = GLITCH_WIDTH_MASK & ~set_mask;
   /* Update all four GPIOs atomically */
   GLITCH_PORT->BSRR = (reset_mask << 16U) | set_mask;
   return 0U;
}

uint8_t GLITCH_SetMux(uint8_t selection)
{
   switch (selection)
   {
       case GLITCH_MUX_BYPASS:
           /* Select original bus signal */
           GLITCH_PORT->BSRR =
               (GLITCH_MUX_MASK << 16U);
           break;
       case GLITCH_MUX_PULSE:
           /* Select FPGA pulse generator */
           GLITCH_PORT->BSRR =
               GLITCH_MUX_MASK;
           break;
       default:
           /* Invalid MUX selection */
           return 1U;
   }
   return 0U;
}


void GLITCH_TriggerHigh(void)
{
   GLITCH_PORT->BSRR = GLITCH_TRIGGER_MASK;
}
void GLITCH_TriggerLow(void)
{
   GLITCH_PORT->BSRR =
       (GLITCH_TRIGGER_MASK << 16U);
}

void GLITCH_Trigger(void)
{
   GLITCH_TriggerHigh();
   BB_DelayNs(GLITCH_TRIGGER_PULSE_NS);
   GLITCH_TriggerLow();
}

uint8_t GLITCH_Configure(
   const GLITCH_Config_t *config)

{

	/* Reject configuration during active transaction */
	if (glitch_state.active == 1U)
	{
	   return 1U;
	}

   /* Validate configuration pointer */
   if (config == NULL)
   {
       return 1U;
   }
   /* Validate enable parameter */
   if (config->enabled > 1U)
   {
       return 1U;
   }
   /* Validate pulse width */
   if (config->width_ns > GLITCH_WIDTH_MAX_NS)
   {
       return 1U;
   }
   /* Reject zero width when enabled */
   if ((config->enabled == 1U) &&
       (config->width_ns == 0U))
   {
       return 1U;
   }

   /* Validate reference edge */
   if ((config->edge != GLITCH_EDGE_RISING) &&
      (config->edge != GLITCH_EDGE_FALLING))
   {
      return 1U;
   }
   /* Validate trigger delay */
   if (config->delay_ns > GLITCH_DELAY_MAX_NS)
   {
      return 1U;
   }

   /* Store configuration */
   glitch_config = *config;
   /* Reset execution state */
   glitch_state.bit_counter = 0U;
   glitch_state.fired = 0U;
   return 0U;
}

void GLITCH_BeginTransaction(void)
{
   /* Ensure trigger is inactive */
   GLITCH_TriggerLow();
   /* Keep original bus signal */
   GLITCH_SetMux(GLITCH_MUX_BYPASS);
   /* Reset execution state */
   glitch_state.bit_counter = 0U;
   glitch_state.fired = 0U;
   /* Configure requested pulse width */
   if (glitch_config.enabled == 1U)
   {
       GLITCH_SetWidth(glitch_config.width_ns);
   }
   else
   {
       GLITCH_SetWidth(0U);
   }

   glitch_state.active = 1U;
}
void GLITCH_EndTransaction(void)
{
   /* Restore safe GPIO state */
   GLITCH_TriggerLow();
   GLITCH_SetMux(GLITCH_MUX_BYPASS);
   GLITCH_SetWidth(0U);

   glitch_state.active = 0U;
}

void GLITCH_CountBit(void)
{
   if (glitch_state.active == 1U)
   {
       glitch_state.bit_counter++;
   }
}

uint32_t GLITCH_GetBitCounter(void)
{
   return glitch_state.bit_counter;
}
uint8_t GLITCH_HasFired(void)
{
   return glitch_state.fired;
}

uint8_t GLITCH_IsActive(void)
{
   return glitch_state.active;
}

uint8_t GLITCH_IsTargetBit(void)
{
   if (glitch_state.active == 0U)
   {
       return 0U;
   }
   if (glitch_config.enabled == 0U)
   {
       return 0U;
   }
   if (glitch_state.fired == 1U)
   {
       return 0U;
   }
   if (glitch_state.bit_counter ==
       glitch_config.target_bit)
   {
       return 1U;
   }
   return 0U;
}

static inline void GLITCH_ExecuteTrigger(void)
{
   if (glitch_config.delay_ns > 0U)
   {
       BB_DelayNs(glitch_config.delay_ns);
   }
   GLITCH_Trigger();
   glitch_state.fired = 1U;
}

uint8_t GLITCH_TryTrigger(void)
{
   if (GLITCH_IsTargetBit() == 0U)
   {
       return 0U;
   }
   GLITCH_ExecuteTrigger();
   return 1U;
}

uint8_t GLITCH_IsTargetEdge(GLITCH_Edge_t edge)
{
   /* Check transaction and target bit */
   if (GLITCH_IsTargetBit() == 0U)
   {
       return 0U;
   }
   /* Check selected reference edge */
   if (edge != glitch_config.edge)
   {
       return 0U;
   }
   return 1U;
}

uint8_t GLITCH_OnClockEdge(GLITCH_Edge_t edge)
{
   if (GLITCH_IsTargetEdge(edge) == 0U)
   {
       return 0U;
   }
   GLITCH_ExecuteTrigger();
   return 1U;
}

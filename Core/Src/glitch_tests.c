/*
 * glitch_tests.c
 *
 *  Created on: Dec 21, 2026
 *      Author: xavier.rocher
 */

#include "glitch_tests.h"
#include "i3c.h"
#include "glitch.h"

volatile GLITCH_TestResult_t glitch_test_result = {0U};
volatile GLITCH_TimingResult_t
   glitch_timing_result[GLITCH_TIMING_TEST_POINTS];

static uint8_t GLITCH_Tests_CheckIdle(uint8_t status)
{
   return (status == BB_I3C_ERR_BROADCAST) &&
          (HSCL_Read() == 1U) &&
          (HSDA_Read() == 1U) &&
          (GLITCH_IsActive() == 0U) &&
          (GLITCH_HasFired() == 0U) &&
          (GLITCH_GetBitCounter() == 9U) &&
          ((GLITCH_PORT->ODR & GLITCH_ALL_MASK) == 0U);
}

void GLITCH_Tests_Reset(void)

{

    glitch_test_result.total = 0U;

    glitch_test_result.passed = 0U;

    glitch_test_result.failed = 0U;

}

static void GLITCH_Tests_Check(uint8_t condition)

{

    glitch_test_result.total++;

    if (condition != 0U)

    {

        glitch_test_result.passed++;

    }

    else

    {

        glitch_test_result.failed++;

    }

}

void GLITCH_Tests_DelayConfig(void)

{

    GLITCH_Config_t config = {

        .enabled    = 0U,

        .width_ns   = 5U,

        .target_bit = 3U,

        .delay_ns   = 0U,

        .edge       = GLITCH_EDGE_RISING

    };

    config.delay_ns = 0U;

    GLITCH_Tests_Check(GLITCH_Configure(&config) == 0U);

    config.delay_ns = 500U;

    GLITCH_Tests_Check(GLITCH_Configure(&config) == 0U);

    config.delay_ns = 1000U;

    GLITCH_Tests_Check(GLITCH_Configure(&config) == 0U);

    config.delay_ns = 1001U;

    GLITCH_Tests_Check(GLITCH_Configure(&config) == 1U);

    config.delay_ns = UINT32_MAX;

    GLITCH_Tests_Check(GLITCH_Configure(&config) == 1U);

}

void GLITCH_Tests_I3CNackRegression(void)
{
   GLITCH_Config_t config = {
       .enabled    = 0U,
       .width_ns   = 0U,
       .target_bit = 0U,
       .delay_ns   = 0U,
       .edge       = GLITCH_EDGE_RISING
   };
   uint8_t status;
   uint8_t rx_data = 0U;
   uint8_t t_bit = 0U;
   status = GLITCH_Configure(&config);
   GLITCH_Tests_Check(status == 0U);
   if (status != 0U)
   {
       return;
   }
   for (uint32_t i = 0U; i < 1000U; i++)
   {
       /* CCC regression */
       status = BB_I3C_SendCCC(BB_I3C_CCC_RSTDAA);
       GLITCH_Tests_Check(
           GLITCH_Tests_CheckIdle(status));
       /* Read regression */
       status = BB_I3C_ReadReg(
           0x2AU, 0x00U, &rx_data, &t_bit);
       GLITCH_Tests_Check(
           GLITCH_Tests_CheckIdle(status));
       /* Write regression */
       status = BB_I3C_WriteReg(
           0x2AU, 0x00U, 0x55U);
       GLITCH_Tests_Check(
           GLITCH_Tests_CheckIdle(status));
   }
}

void GLITCH_Tests_DwtTiming(void)
{
   volatile uint32_t delays[3] = {
       100U, 500U, 1000U
   };
   for (uint32_t i = 0U; i < 3U; i++)
   {
       uint32_t min = UINT32_MAX;
       uint32_t max = 0U;
       uint64_t sum = 0U;
       uint32_t delay = delays[i];
       for (uint32_t j = 0U; j < 1000U; j++)
       {
           uint32_t start = DWT->CYCCNT;
           BB_DelayNs(delay);
           uint32_t elapsed = DWT->CYCCNT - start;
           if (elapsed < min)
           {
               min = elapsed;
           }
           if (elapsed > max)
           {
               max = elapsed;
           }
           sum += elapsed;
       }
       glitch_timing_result[i].requested_ns = delay;
       glitch_timing_result[i].samples = 1000U;
       glitch_timing_result[i].min_cycles = min;
       glitch_timing_result[i].max_cycles = max;
       glitch_timing_result[i].avg_cycles =
           (uint32_t)(sum / 1000U);
       /* Verify minimum requested duration */
       GLITCH_Tests_Check(
           min >= ((delay + BB_CYCLE_NS - 1U)
                   / BB_CYCLE_NS));
   }
}

void GLITCH_Tests_ConfigValidation(void)
{
   GLITCH_Config_t config = {
       .enabled    = 0U,
       .width_ns   = 0U,
       .target_bit = 0U,
       .delay_ns   = 0U,
       .edge       = GLITCH_EDGE_RISING
   };
   /* Valid disabled configuration */
   GLITCH_Tests_Check(
       GLITCH_Configure(&config) == 0U);
   /* Null pointer */
   GLITCH_Tests_Check(
       GLITCH_Configure(NULL) == 1U);
   /* Invalid enable parameter */
   config.enabled = 2U;
   GLITCH_Tests_Check(
       GLITCH_Configure(&config) == 1U);
   config.enabled = 0U;
   /* Invalid width */
   config.width_ns = GLITCH_WIDTH_MAX_NS + 1U;
   GLITCH_Tests_Check(
       GLITCH_Configure(&config) == 1U);
   /* Zero width when enabled */
   config.enabled = 1U;
   config.width_ns = 0U;
   GLITCH_Tests_Check(
       GLITCH_Configure(&config) == 1U);
   /* Invalid edge */
   config.enabled = 0U;
   config.edge = (GLITCH_Edge_t)2U;
   GLITCH_Tests_Check(
       GLITCH_Configure(&config) == 1U);
}

void GLITCH_Tests_TransactionState(void)
{
   GLITCH_Config_t config = {
       .enabled    = 0U,
       .width_ns   = 0U,
       .target_bit = 0U,
       .delay_ns   = 0U,
       .edge       = GLITCH_EDGE_RISING
   };
   /* Test 1: Valid configuration */
   GLITCH_Tests_Check(
       GLITCH_Configure(&config) == 0U);
   /* Test 2: Initially inactive */
   GLITCH_Tests_Check(
       GLITCH_IsActive() == 0U);
   /* Test 3: Counter inactive */
   GLITCH_CountBit();
   GLITCH_Tests_Check(
       GLITCH_GetBitCounter() == 0U);
   GLITCH_BeginTransaction();
   /* Test 4: Transaction active */
   GLITCH_Tests_Check(
       GLITCH_IsActive() == 1U);
   /* Test 5: Counter reset */
   GLITCH_Tests_Check(
       GLITCH_GetBitCounter() == 0U);
   /* Test 6: Fired flag reset */
   GLITCH_Tests_Check(
       GLITCH_HasFired() == 0U);
   GLITCH_CountBit();
   GLITCH_CountBit();
   GLITCH_CountBit();
   /* Test 7: Active counter */
   GLITCH_Tests_Check(
       GLITCH_GetBitCounter() == 3U);
   /* Test 8: Reject configuration while active */
   config.delay_ns = 500U;
   GLITCH_Tests_Check(
       GLITCH_Configure(&config) == 1U);
   /* Test 9: Preserve counter */
   GLITCH_Tests_Check(
       GLITCH_GetBitCounter() == 3U);
   GLITCH_EndTransaction();
   /* Test 10: Transaction inactive */
   GLITCH_Tests_Check(
       GLITCH_IsActive() == 0U);
   /* Test 11: Preserve final count */
   GLITCH_Tests_Check(
       GLITCH_GetBitCounter() == 3U);
   /* Test 12: GPIO cleanup */
   GLITCH_Tests_Check(
       (GLITCH_PORT->ODR & GLITCH_ALL_MASK) == 0U);
   GLITCH_CountBit();
   /* Test 13: Counter stopped */
   GLITCH_Tests_Check(
       GLITCH_GetBitCounter() == 3U);
   GLITCH_BeginTransaction();
   /* Test 14: Restart counter */
   GLITCH_Tests_Check(
       GLITCH_GetBitCounter() == 0U);
   GLITCH_EndTransaction();
   /* Test 15: Final inactive state */
   GLITCH_Tests_Check(
       GLITCH_IsActive() == 0U);
}

void GLITCH_Tests_RunAll(void)
{
   GLITCH_Tests_Reset();
   GLITCH_Tests_ConfigValidation();
   GLITCH_Tests_DelayConfig();
   GLITCH_Tests_TransactionState();
   GLITCH_Tests_I3CNackRegression();
   GLITCH_Tests_DwtTiming();
}

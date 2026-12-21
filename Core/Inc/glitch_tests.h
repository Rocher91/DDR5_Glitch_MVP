/*
 * glitch_tests.h
 *
 *  Created on: Dec 21, 2026
 *      Author: xavier.rocher
 */

#ifndef INC_GLITCH_TESTS_H_
#define INC_GLITCH_TESTS_H_

#include <stdint.h>
typedef struct
{
   uint32_t total;
   uint32_t passed;
   uint32_t failed;
} GLITCH_TestResult_t;

#define GLITCH_TIMING_TEST_POINTS 3U
typedef struct
{
   uint32_t requested_ns;
   uint32_t samples;
   uint32_t min_cycles;
   uint32_t max_cycles;
   uint32_t avg_cycles;
} GLITCH_TimingResult_t;
extern volatile GLITCH_TimingResult_t
   glitch_timing_result[GLITCH_TIMING_TEST_POINTS];

void GLITCH_Tests_DwtTiming(void);

extern volatile GLITCH_TestResult_t glitch_test_result;
/* Test management */
void GLITCH_Tests_Reset(void);
/* Configuration tests */
void GLITCH_Tests_DelayConfig(void);

void GLITCH_Tests_I3CNackRegression(void);

void GLITCH_Tests_ConfigValidation(void);

void GLITCH_Tests_TransactionState(void);

void GLITCH_Tests_RunAll(void);

#endif /* INC_GLITCH_TESTS_H_ */

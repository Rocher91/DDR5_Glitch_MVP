/*
 * i3c.h
 *
 *  Created on: Dec 15, 2026
 *      Author: Xavi
 */

#ifndef INC_I3C_H_
#define INC_I3C_H_

#include "bitbang.h"

/* I3C timing - Initial test configuration */
#define BB_I3C_DELAY_NS       10000U

/* I3C broadcast address */
#define BB_I3C_BROADCAST_ADDR 0x7EU

/* Common Command Codes */
#define BB_I3C_CCC_RSTDAA     0x06U
#define BB_I3C_CCC_SETAASA    0x29U

/* Initialization */
void BB_I3C_Init(void);

/* Bus control */
void BB_I3C_Start(void);
void BB_I3C_Stop(void);

void BB_I3C_WriteBit_OD(uint8_t bit);
void BB_I3C_WriteBit_PP(uint8_t bit);

uint8_t BB_I3C_ReadBit_OD(void);

uint8_t BB_I3C_WriteAddress_OD(
    uint8_t address,
    uint8_t rw);

uint8_t BB_I3C_OddParity(uint8_t data);
void BB_I3C_WriteByte_PP(uint8_t data);

uint8_t BB_I3C_SendCCC(uint8_t ccc);


#endif /* INC_I3C_H_ */

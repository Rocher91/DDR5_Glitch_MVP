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
#define BB_I3C_DELAY_NS       5000U

/* I3C broadcast address */
#define BB_I3C_BROADCAST_ADDR 0x7EU

/* Common Command Codes */
#define BB_I3C_CCC_RSTDAA     0x06U
#define BB_I3C_CCC_SETAASA    0x29U
#define BB_I3C_OK               0U
#define BB_I3C_ERR_BROADCAST    1U
#define BB_I3C_ERR_ADDR_W       2U
#define BB_I3C_ERR_ADDR_R       3U



uint8_t BB_I3C_ReadReg(
   uint8_t address,
   uint8_t reg,
   uint8_t *data,
   uint8_t *t_bit);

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

void BB_I3C_RepeatedStart(void);
uint8_t BB_I3C_WriteAddress_PP(
   uint8_t address,
   uint8_t rw);

uint8_t BB_I3C_ReadBit_PP(void);
uint8_t BB_I3C_ReadData8_PP(void);

uint8_t BB_I3C_EndRead(void);
uint8_t BB_I3C_ReadACK_Write(void);
uint8_t BB_I3C_ReadACK_Read(void);
void BB_I3C_WriteLastBit_Read_PP(void);
uint8_t BB_I3C_WriteReg( uint8_t address,uint8_t reg,uint8_t data);


#endif /* INC_I3C_H_ */

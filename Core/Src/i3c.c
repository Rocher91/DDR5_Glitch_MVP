/*
 * i3c.c
 *
 *  Created on: Dec 15, 2026
 *      Author: Xavi
 */

#include "i3c.h"


volatile uint8_t debug_scl_before_start;
volatile uint8_t debug_sda_before_start;
volatile uint8_t debug_scl_after_stop;
volatile uint8_t debug_sda_after_stop;
volatile uint8_t debug_ack_before;
volatile uint8_t debug_ack_early;
volatile uint8_t debug_ack_late;


void BB_I3C_Init(void)
{
    /* Release SDA and SCL initially */
    HSDA_HighZ();
    HSCL_HighZ();
}

void BB_I3C_Start(void)
{
   /* Release both lines */
   HSDA_HighZ();
   HSCL_HighZ();
   BB_DelayNs(BB_I3C_DELAY_NS);
   /* Generate START in open-drain */
   HSDA_Low();
   BB_DelayNs(BB_I3C_DELAY_NS);
   HSCL_Low();
}

void BB_I3C_Stop(void)
{
   /* Prepare STOP condition */
   HSCL_Low();
   HSDA_Low();
   BB_DelayNs(BB_I3C_DELAY_NS);
   /* Drive clock HIGH */
   HSCL_High();
   BB_DelayNs(BB_I3C_DELAY_NS);
   /* Generate STOP */
   HSDA_HighZ();
   BB_DelayNs(BB_I3C_DELAY_NS);
   /* Release clock during idle */
   HSCL_HighZ();
}

void BB_I3C_WriteBit_OD(uint8_t bit)
{
   /* Ensure clock is LOW */
   HSCL_Low();
   /* Set SDA in open-drain mode */
   if (bit)
   {
       HSDA_HighZ();
   }
   else
   {
       HSDA_Low();
   }
   BB_DelayNs(BB_I3C_DELAY_NS);
   /* Release clock line */
   HSCL_HighZ();
   BB_DelayNs(BB_I3C_DELAY_NS);
   /* Finish clock pulse */
   HSCL_Low();
}


void BB_I3C_WriteBit_PP(uint8_t bit)
{
   HSCL_Low();
   if (bit)
   {
       HSDA_High();
   }
   else
   {
       HSDA_Low();
   }
   BB_DelayNs(BB_I3C_DELAY_NS);
   HSCL_High();
   BB_DelayNs(BB_I3C_DELAY_NS);
   HSCL_Low();
}

uint8_t BB_I3C_ReadBit_OD(void)
{
   uint8_t bit;
   HSCL_Low();
   HSDA_HighZ();
   BB_DelayNs(BB_I3C_DELAY_NS);
   debug_ack_before = HSDA_Read();
   if (debug_ack_before == 0U)
   {
      HSDA_Low();
   }
   HSCL_HighZ();
   BB_DelayNs(100U);
   debug_ack_early = HSDA_Read();
   BB_DelayNs(4400U);
   debug_ack_late = HSDA_Read();
   bit = debug_ack_before;
   BB_DelayNs(4500U);
   HSCL_Low();
   return bit;
}

uint8_t BB_I3C_WriteAddress_OD(
    uint8_t address,
    uint8_t rw)
{
    uint8_t data;

    data = (address << 1) | (rw & 1U);

    for (uint8_t i = 0; i < 8; i++)
    {
        BB_I3C_WriteBit_OD(
            (data >> (7U - i)) & 1U);
    }

    /* Receive ACK/NACK */
    return BB_I3C_ReadBit_OD();
}

uint8_t BB_I3C_OddParity(uint8_t data)
{
    uint8_t parity = 1U;

    for (uint8_t i = 0; i < 8; i++)
    {
        parity ^= (data >> i) & 1U;
    }

    return parity;
}

void BB_I3C_WriteByte_PP(uint8_t data)
{
    /* Transmit 8 bits, MSB first */
    for (uint8_t i = 0; i < 8; i++)
    {
        BB_I3C_WriteBit_PP(
            (data >> (7U - i)) & 1U);
    }

    /* Transmit odd parity T-bit */
    BB_I3C_WriteBit_PP(
        BB_I3C_OddParity(data));
}

uint8_t BB_I3C_SendCCC(uint8_t ccc)
{
    uint8_t ack;

    BB_I3C_Start();

    /* Broadcast address in open-drain */
    ack = BB_I3C_WriteAddress_OD(
        BB_I3C_BROADCAST_ADDR, 0U);

    if (ack != 0U)
    {
        BB_I3C_Stop();
        return 1U;
    }

    /* CCC in push-pull with odd parity */
    BB_I3C_WriteByte_PP(ccc);

    BB_I3C_Stop();

    return 0U;
}

void BB_I3C_RepeatedStart(void)
{
   /* Ensure clock is LOW */
   HSCL_Clear();
   /* Drive SDA HIGH */
   HSDA_High();
   BB_DelayNs(BB_I3C_DELAY_NS);
   /* Drive SCL HIGH */
   HSCL_Set();
   BB_DelayNs(BB_I3C_DELAY_NS);
   /* Repeated START condition */
   HSDA_Low();
   BB_DelayNs(BB_I3C_DELAY_NS);
   HSCL_Clear();
}

uint8_t BB_I3C_WriteAddress_PP(
   uint8_t address,
   uint8_t rw)
{
   uint8_t data;
   data = (address << 1) | (rw & 1U);
   /* Transmit address + R/W */
   for (uint8_t i = 0; i < 8; i++)
   {
       BB_I3C_WriteBit_PP(
           (data >> (7U - i)) & 1U);
   }
   /* Release SDA and receive ACK/NACK */
   return BB_I3C_ReadBit_OD();
}

uint8_t BB_I3C_ReadBit_PP(void)
{
   uint8_t bit;
   HSCL_Clear();
   /* Target controls SDA */
   HSDA_HighZ();
   BB_DelayNs(BB_I3C_DELAY_NS);
   HSCL_Set();
   BB_DelayNs(BB_I3C_DELAY_NS / 2U);
   /* Sample received bit */
   bit = HSDA_Read();
   BB_DelayNs(BB_I3C_DELAY_NS / 2U);
   HSCL_Clear();
   return bit;
}

uint8_t BB_I3C_ReadData8_PP(void)
{
   uint8_t data = 0U;
   HSDA_HighZ();
   for (uint8_t i = 0; i < 8U; i++)
   {
       data = (data << 1U) |
              BB_I3C_ReadBit_PP();
   }
   return data;
}

uint8_t BB_I3C_EndRead(void)
{
   uint8_t t_bit;
   /* Release SDA for target T-bit */
   HSCL_Clear();
   HSDA_HighZ();
   BB_DelayNs(BB_I3C_DELAY_NS);
   /* Ninth clock pulse */
   HSCL_Set();
   BB_DelayNs(BB_I3C_DELAY_NS / 2U);
   /* Sample T-bit */
   t_bit = HSDA_Read();
   if (t_bit == 1U)
   {
       /* Controller terminates read */
       HSDA_Low();
   }
   BB_DelayNs(BB_I3C_DELAY_NS / 2U);
   HSCL_Clear();
   return t_bit;
}

uint8_t BB_I3C_ReadReg(
   uint8_t address,
   uint8_t reg,
   uint8_t *data,
   uint8_t *t_bit)
{
   /* Broadcast address */
   BB_I3C_Start();
   if (BB_I3C_WriteAddress_OD(
           BB_I3C_BROADCAST_ADDR, 0U))
   {
       BB_I3C_Stop();
       return BB_I3C_ERR_BROADCAST;
   }
   /* Target address + Write */
   BB_I3C_RepeatedStart();
   if (BB_I3C_WriteAddress_PP(address, 0U))
   {
       BB_I3C_Stop();
       return BB_I3C_ERR_ADDR_W;
   }
   /* Register address + odd parity */
   BB_I3C_WriteByte_PP(reg);
   /* Target address + Read */
   BB_I3C_RepeatedStart();
   if (BB_I3C_WriteAddress_PP(address, 1U))
   {
       BB_I3C_Stop();
       return BB_I3C_ERR_ADDR_R;
   }
   /* Receive one SDR data byte */
   *data = BB_I3C_ReadData8_PP();
   /* Terminate read */
   *t_bit = BB_I3C_EndRead();
   BB_I3C_Stop();
   return BB_I3C_OK;
}








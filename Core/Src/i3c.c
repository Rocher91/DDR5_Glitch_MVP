/*
 * i3c.c
 *
 *  Created on: Dec 15, 2026
 *      Author: Xavi
 */

#include "i3c.h"
#include "glitch.h"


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
   GLITCH_CountBit();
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
   /* Rising edge */
   HSCL_High();
   GLITCH_OnClockEdge(GLITCH_EDGE_RISING);
   BB_DelayNs(BB_I3C_DELAY_NS);
   /* Falling edge */
   HSCL_Low();
   GLITCH_OnClockEdge(GLITCH_EDGE_FALLING);
   /* Advance to next bit */
   GLITCH_CountBit();
}

uint8_t BB_I3C_ReadBit_OD(void)
{
   uint8_t bit;
   HSCL_Low();
   HSDA_HighZ();
   BB_DelayNs(BB_I3C_DELAY_NS);
   HSCL_HighZ();
   BB_DelayNs(BB_I3C_DELAY_NS / 2U);
   bit = HSDA_Read();
   BB_DelayNs(BB_I3C_DELAY_NS / 2U);
   HSCL_Low();
   GLITCH_CountBit();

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
    if (rw == 0U)
    {
       return BB_I3C_ReadACK_Write();
    }
    else
    {
       return BB_I3C_ReadACK_Read();
    }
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
   GLITCH_BeginTransaction();
   BB_I3C_Start();
   /* Broadcast address in open-drain */
   ack = BB_I3C_WriteAddress_OD(
       BB_I3C_BROADCAST_ADDR, 0U);
   if (ack != 0U)
   {
       BB_I3C_Stop();
       GLITCH_EndTransaction();
       return 1U;
   }
   /* CCC in push-pull with odd parity */
   BB_I3C_WriteByte_PP(ccc);
   BB_I3C_Stop();
   GLITCH_EndTransaction();
   return 0U;
}

void BB_I3C_RepeatedStart(void)
{
   /* Ensure clock is LOW */
   HSCL_Low();
   /* Drive SDA HIGH */
   HSDA_High();
   BB_DelayNs(BB_I3C_DELAY_NS);
   /* Drive SCL HIGH */
   HSCL_High();
   BB_DelayNs(BB_I3C_DELAY_NS);
   /* Repeated START condition */
   HSDA_Low();
   BB_DelayNs(BB_I3C_DELAY_NS);
   HSCL_Low();
}

uint8_t BB_I3C_WriteAddress_PP(uint8_t addr7, uint8_t rw)
{
   /* Transmit the 7-bit target address */
   for (uint8_t i = 0U; i < 7U; i++)
   {
       BB_I3C_WriteBit_PP((addr7 >> 6U) & 0x01U);
       addr7 <<= 1U;
   }
   if (rw == 0U)
   {
       /* Write direction */
       BB_I3C_WriteBit_PP(0U);
       HSDA_HighZ();
       return BB_I3C_ReadACK_Write();
   }
   else
   {
       /* Read direction with early SDA release */
       BB_I3C_WriteLastBit_Read_PP();
       return BB_I3C_ReadACK_Read();
   }
}


uint8_t BB_I3C_ReadBit_PP(void)
{
   uint8_t bit;
   HSCL_Low();
   /* Target controls SDA */
   HSDA_HighZ();
   BB_DelayNs(BB_I3C_DELAY_NS);
   HSCL_High();
   BB_DelayNs(BB_I3C_DELAY_NS / 2U);
   /* Sample received bit */
   bit = HSDA_Read();
   BB_DelayNs(BB_I3C_DELAY_NS / 2U);
   HSCL_Low();
   GLITCH_CountBit();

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
   HSCL_Low();
   HSDA_HighZ();
   BB_DelayNs(BB_I3C_DELAY_NS);
   /* Sample target T-bit before rising edge */
   t_bit = HSDA_Read();
   if (t_bit == 0U)
   {
       /* Target terminates read: maintain SDA LOW */
       HSDA_Low();
   }
   /* Ninth clock pulse */
   HSCL_High();
   BB_DelayNs(BB_I3C_DELAY_NS / 2U);
   if (t_bit == 1U)
   {
       /* Target releases SDA.
        * Controller generates Repeated START.
        */
       HSDA_Low();
   }
   BB_DelayNs(BB_I3C_DELAY_NS / 2U);
   HSCL_Low();
   GLITCH_CountBit();

   return t_bit;
}


uint8_t BB_I3C_ReadReg(
   uint8_t address,
   uint8_t reg,
   uint8_t *data,
   uint8_t *t_bit)
{
   GLITCH_BeginTransaction();
   /* Broadcast address */
   BB_I3C_Start();
   if (BB_I3C_WriteAddress_OD(
           BB_I3C_BROADCAST_ADDR, 0U))
   {
       BB_I3C_Stop();
       GLITCH_EndTransaction();
       return BB_I3C_ERR_BROADCAST;
   }
   /* Target address + Write */
   BB_I3C_RepeatedStart();
   if (BB_I3C_WriteAddress_PP(address, 0U))
   {
       BB_I3C_Stop();
       GLITCH_EndTransaction();
       return BB_I3C_ERR_ADDR_W;
   }
   /* First register address byte */
   BB_I3C_WriteByte_PP(reg & 0x7FU);
   /* Second register address byte */
   BB_I3C_WriteByte_PP((reg >> 7U) & 0x01U);
   /* Target address + Read */
   BB_I3C_RepeatedStart();
   if (BB_I3C_WriteAddress_PP(address, 1U))
   {
       BB_I3C_Stop();
       GLITCH_EndTransaction();
       return BB_I3C_ERR_ADDR_R;
   }
   /* Receive one SDR data byte */
   *data = BB_I3C_ReadData8_PP();
   /* Terminate read */
   *t_bit = BB_I3C_EndRead();
   BB_I3C_Stop();
   GLITCH_EndTransaction();
   return BB_I3C_OK;
}

uint8_t BB_I3C_ReadACK_Write(void)
{
   uint8_t ack;
   HSCL_Low();
   HSDA_HighZ();
   BB_DelayNs(BB_I3C_DELAY_NS);
   /* Sample target ACK */
   ack = HSDA_Read();
   if (ack == 0U)
   {
       /* Maintain SDA LOW during handover */
       HSDA_Low();
   }
   HSCL_HighZ();
   /* Preserve previously tested ACK timing */
   BB_DelayNs(9000U);
   HSCL_Low();
   GLITCH_CountBit();

   return ack;
}

uint8_t BB_I3C_ReadACK_Read(void)
{
   uint8_t ack;
   HSCL_Low();
   HSDA_HighZ();
   BB_DelayNs(BB_I3C_DELAY_NS);
   ack = HSDA_Read();
   HSCL_HighZ();
   BB_DelayNs(BB_I3C_DELAY_NS);
   HSCL_Low();
   GLITCH_CountBit();

   return ack;
}

void BB_I3C_WriteLastBit_Read_PP(void)
{
   HSCL_Low();
   /* R/W = 1 */
   HSDA_High();
   BB_DelayNs(BB_I3C_DELAY_NS);
   HSCL_High();
   BB_DelayNs(BB_I3C_DELAY_NS / 2U);
   /* Release SDA during SCL HIGH */
   //LL_GPIO_ResetOutputPin(GPIOB, LL_GPIO_PIN_10);
   HSDA_HighZ();
   //LL_GPIO_SetOutputPin(GPIOB, LL_GPIO_PIN_10);
   BB_DelayNs(BB_I3C_DELAY_NS / 2U);
   HSCL_Low();
   GLITCH_CountBit();
}

uint8_t BB_I3C_WriteReg(
   uint8_t address,
   uint8_t reg,
   uint8_t data)
{
   GLITCH_BeginTransaction();
   /* Broadcast address */
   BB_I3C_Start();
   if (BB_I3C_WriteAddress_OD(
           BB_I3C_BROADCAST_ADDR, 0U))
   {
       BB_I3C_Stop();
       GLITCH_EndTransaction();
       return BB_I3C_ERR_BROADCAST;
   }
   /* Target address + Write */
   BB_I3C_RepeatedStart();
   if (BB_I3C_WriteAddress_PP(address, 0U))
   {
       BB_I3C_Stop();
       GLITCH_EndTransaction();
       return BB_I3C_ERR_ADDR_W;
   }
   /* First register address byte */
   BB_I3C_WriteByte_PP(reg & 0x7FU);
   /* Second register address byte */
   BB_I3C_WriteByte_PP((reg >> 7U) & 0x01U);
   /* Register data + odd parity */
   BB_I3C_WriteByte_PP(data);
   /* Terminate transaction */
   BB_I3C_Stop();
   GLITCH_EndTransaction();
   return BB_I3C_OK;
}







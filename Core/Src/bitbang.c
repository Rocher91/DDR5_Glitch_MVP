/*
 * bitbang.c
 *
 *  Created on: Dec 15, 2026
 *      Author: Xavi
 */

#include "bitbang.h"

void BB_Init(void)
{
   /* Enable DWT cycle counter */
   CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
   DWT->CYCCNT = 0;
   DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
   /* Release both bus lines */
   HSCL_HighZ();
   HSDA_HighZ();
   /* Configure output type */
   LL_GPIO_SetPinOutputType(
       GPIOB, HSCL_Pin | HSDA_Pin,
       LL_GPIO_OUTPUT_PUSHPULL);
   /* Configure output speed */
   LL_GPIO_SetPinSpeed(
       GPIOB, HSCL_Pin,
       LL_GPIO_SPEED_FREQ_VERY_HIGH);
   LL_GPIO_SetPinSpeed(
       GPIOB, HSDA_Pin,
       LL_GPIO_SPEED_FREQ_VERY_HIGH);
   /* Disable internal pull-up/down */
   LL_GPIO_SetPinPull(
       GPIOB, HSCL_Pin, LL_GPIO_PULL_NO);
   LL_GPIO_SetPinPull(
       GPIOB, HSDA_Pin, LL_GPIO_PULL_NO);
}

void BB_I2C_Start(void)
{
    /* Release both bus lines */
    HSDA_HighZ();
    HSCL_HighZ();

    BB_DelayNs(BB_I2C_DELAY_NS);

    /* START: SDA falling while SCL is HIGH */
    HSDA_Low();

    BB_DelayNs(BB_I2C_DELAY_NS);

    HSCL_Low();
}

void BB_I2C_Stop(void)
{
    /* Ensure both lines are LOW */
    HSCL_Low();
    HSDA_Low();

    BB_DelayNs(BB_I2C_DELAY_NS);

    /* Release clock line */
    HSCL_HighZ();

    BB_DelayNs(BB_I2C_DELAY_NS);

    /* STOP: SDA rising while SCL is HIGH */
    HSDA_HighZ();

    BB_DelayNs(BB_I2C_DELAY_NS);
}

void BB_I2C_WriteBit(uint8_t bit)
{
    /* Ensure clock is LOW */
    HSCL_Low();

    /* Set data */
    if (bit)
    {
        HSDA_HighZ();
    }
    else
    {
        HSDA_Low();
    }

    BB_DelayNs(BB_I2C_DELAY_NS);

    /* Release clock */
    HSCL_HighZ();

    BB_DelayNs(BB_I2C_DELAY_NS);

    /* Finish clock pulse */
    HSCL_Low();
}

uint8_t BB_I2C_ReadBit(void)
{
    uint8_t bit;

    /* Ensure clock is LOW */
    HSCL_Low();

    /* Release data line */
    HSDA_HighZ();

    BB_DelayNs(BB_I2C_DELAY_NS);

    /* Release clock */
    HSCL_HighZ();

    BB_DelayNs(BB_I2C_DELAY_NS / 2U);

    /* Sample data */
    bit = HSDA_Read();

    BB_DelayNs(BB_I2C_DELAY_NS / 2U);

    /* Finish clock pulse */
    HSCL_Low();

    return bit;
}

uint8_t BB_I2C_WriteByte(uint8_t data)
{
    /* Transmit 8 bits, MSB first */
    for (uint8_t i = 0; i < 8; i++)
    {
        BB_I2C_WriteBit((data >> (7U - i)) & 0x01U);
    }

    /* Read ACK/NACK from target */
    return BB_I2C_ReadBit();
}

uint8_t BB_I2C_ReadByte(uint8_t ack)
{
    uint8_t data = 0;

    /* Receive 8 bits, MSB first */
    for (uint8_t i = 0; i < 8; i++)
    {
        data = (data << 1) | BB_I2C_ReadBit();
    }

    /* Send ACK or NACK */
    BB_I2C_WriteBit(ack);

    return data;
}

void BB_I2C_RepeatedStart(void)
{
    /* Ensure clock is LOW */
    HSCL_Low();

    /* Release SDA */
    HSDA_HighZ();

    BB_DelayNs(BB_I2C_DELAY_NS);

    /* Release SCL */
    HSCL_HighZ();

    BB_DelayNs(BB_I2C_DELAY_NS);

    /* Repeated START condition */
    HSDA_Low();

    BB_DelayNs(BB_I2C_DELAY_NS);

    HSCL_Low();
}

uint8_t BB_I2C_ReadReg(
    uint8_t address,
    uint8_t reg,
    uint8_t *data)
{
    BB_I2C_Start();

    /* Target address + Write */
    if (BB_I2C_WriteByte(address << 1))
    {
        BB_I2C_Stop();
        return BB_I2C_ERR_ADDR_W;
    }

    /* Register address */
    if (BB_I2C_WriteByte(reg))
    {
        BB_I2C_Stop();
        return BB_I2C_ERR_REG;
    }

    BB_I2C_RepeatedStart();

    /* Target address + Read */
    if (BB_I2C_WriteByte((address << 1) | 1U))
    {
        BB_I2C_Stop();
        return BB_I2C_ERR_ADDR_R;
    }

    /* Read one byte and send NACK */
    *data = BB_I2C_ReadByte(1U);

    BB_I2C_Stop();

    return BB_I2C_OK;
}

uint8_t BB_I2C_WriteReg(
    uint8_t address,
    uint8_t reg,
    uint8_t data)
{
    BB_I2C_Start();

    /* Target address + Write */
    if (BB_I2C_WriteByte(address << 1))
    {
        BB_I2C_Stop();
        return BB_I2C_ERR_ADDR_W;
    }

    /* Register address */
    if (BB_I2C_WriteByte(reg))
    {
        BB_I2C_Stop();
        return BB_I2C_ERR_REG;
    }

    /* Register data */
    if (BB_I2C_WriteByte(data))
    {
        BB_I2C_Stop();
        return BB_I2C_ERR_DATA;
    }

    BB_I2C_Stop();

    return BB_I2C_OK;
}

uint8_t BB_I2C_ReadRegs(
   uint8_t address,
   uint8_t reg,
   uint8_t *data,
   uint16_t length)
{
   /* Validate parameters */
   if ((data == NULL) ||
       (length == 0U) ||
       (address > 0x7FU))
   {
       return BB_I2C_ERR_PARAM;
   }
   BB_I2C_Start();
   /* Target address + Write */
   if (BB_I2C_WriteByte(address << 1))
   {
       BB_I2C_Stop();
       return BB_I2C_ERR_ADDR_W;
   }
   /* Register address */
   if (BB_I2C_WriteByte(reg))
   {
       BB_I2C_Stop();
       return BB_I2C_ERR_REG;
   }
   BB_I2C_RepeatedStart();
   /* Target address + Read */
   if (BB_I2C_WriteByte((address << 1) | 1U))
   {
       BB_I2C_Stop();
       return BB_I2C_ERR_ADDR_R;
   }
   /* Sequential read */
   for (uint16_t i = 0U; i < length; i++)
   {
       if (i == (length - 1U))
       {
           /* Last byte: NACK */
           data[i] = BB_I2C_ReadByte(1U);
       }
       else
       {
           /* Continue reading: ACK */
           data[i] = BB_I2C_ReadByte(0U);
       }
   }
   BB_I2C_Stop();
   return BB_I2C_OK;
  }

uint8_t BB_I2C_WriteRegs(
   uint8_t address,
   uint8_t reg,
   const uint8_t *data,
   uint16_t length)
{
   /* Validate parameters */
   if ((data == NULL) ||
       (length == 0U) ||
       (address > 0x7FU))
   {
       return BB_I2C_ERR_PARAM;
   }
   BB_I2C_Start();
   /* Target address + Write */
   if (BB_I2C_WriteByte(address << 1))
   {
       BB_I2C_Stop();
       return BB_I2C_ERR_ADDR_W;
   }
   /* Register address */
   if (BB_I2C_WriteByte(reg))
   {
       BB_I2C_Stop();
       return BB_I2C_ERR_REG;
   }
   /* Sequential write */
   for (uint16_t i = 0U; i < length; i++)
   {
       if (BB_I2C_WriteByte(data[i]))
       {
           BB_I2C_Stop();
           return BB_I2C_ERR_DATA;
       }
   }
   BB_I2C_Stop();
   return BB_I2C_OK;
}

/*
 * i3c.c
 *
 *  Created on: Dec 15, 2026
 *      Author: Xavi
 */

#include "i3c.h"

void BB_I3C_Init(void)
{
    /* Release SDA and SCL initially */
    HSDA_HighZ();
    HSCL_HighZ();
}

void BB_I3C_Start(void)
{
    /* Bus idle */
    HSDA_HighZ();
    HSCL_High();

    BB_DelayNs(BB_I3C_DELAY_NS);

    /* START condition */
    HSDA_Low();

    BB_DelayNs(BB_I3C_DELAY_NS);

    HSCL_Clear();
}

void BB_I3C_Stop(void)
{
    /* Prepare STOP condition */
    HSCL_Low();
    HSDA_Low();

    BB_DelayNs(BB_I3C_DELAY_NS);

    HSCL_Set();

    BB_DelayNs(BB_I3C_DELAY_NS);

    /* Release SDA */
    HSDA_HighZ();

    BB_DelayNs(BB_I3C_DELAY_NS);
}

void BB_I3C_WriteBit_OD(uint8_t bit)
{
    HSCL_Clear();

    if (bit)
    {
        HSDA_HighZ();
    }
    else
    {
        HSDA_Low();
    }

    BB_DelayNs(BB_I3C_DELAY_NS);

    HSCL_Set();

    BB_DelayNs(BB_I3C_DELAY_NS);

    HSCL_Clear();
}


void BB_I3C_WriteBit_PP(uint8_t bit)
{
    HSCL_Clear();

    if (bit)
    {
        HSDA_High();
    }
    else
    {
        HSDA_Low();
    }

    BB_DelayNs(BB_I3C_DELAY_NS);

    HSCL_Set();

    BB_DelayNs(BB_I3C_DELAY_NS);

    HSCL_Clear();
}

uint8_t BB_I3C_ReadBit_OD(void)
{
    uint8_t bit;

    HSCL_Clear();
    HSDA_HighZ();

    BB_DelayNs(BB_I3C_DELAY_NS);

    HSCL_Set();

    BB_DelayNs(BB_I3C_DELAY_NS / 2U);

    bit = HSDA_Read();

    BB_DelayNs(BB_I3C_DELAY_NS / 2U);

    HSCL_Clear();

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


/**
 * @file BLE_UART.c
 * @brief Source code for the BLE UART driver (Adafruit Bluefruit LE UART Friend).
 *
 * @author Cristian Garcia
 */

#include "../inc/BLE_UART.h"

void BLE_UART_Init()
{
    // P9.6 and P9.7 as UART pins (primary function)
    P9->SEL0 |= 0xC0;
    P9->SEL1 &= ~0xC0;

    // P1.6 as GPIO output for the MOD pin
    P1->SEL0 &= ~0x40;
    P1->SEL1 &= ~0x40;
    P1->DIR |= 0x40;

    // Hold EUSCI_A3 in reset while configuring
    EUSCI_A3->CTLW0 |= 0x01;

    // No oversampling or modulation
    EUSCI_A3->MCTLW &= ~0xFF;

    // No parity
    EUSCI_A3->CTLW0 &= ~0x8000;

    // Odd parity (ignored since parity is disabled)
    EUSCI_A3->CTLW0 &= ~0x4000;

    // LSB first
    EUSCI_A3->CTLW0 &= ~0x2000;

    // 8-bit data
    EUSCI_A3->CTLW0 &= ~0x1000;

    // One stop bit
    EUSCI_A3->CTLW0 &= ~0x0800;

    // UART mode, asynchronous
    EUSCI_A3->CTLW0 &= ~0x0600;
    EUSCI_A3->CTLW0 &= ~0x0100;

    // Clock source = SMCLK (12 MHz)
    EUSCI_A3->CTLW0 |= 0x00C0;

    // Baud rate: 12,000,000 / 9600 = 1250
    EUSCI_A3->BRW = 1250;

    // Disable UCTXCPTIE (bit 3) and UCSTTIE (bit 2)
    EUSCI_A3->IE &= ~0x0C;

    // Enable UCTXIE (bit 1) and UCRXIE (bit 0)
    EUSCI_A3->IE |= 0x03;

    // Release from reset
    EUSCI_A3->CTLW0 &= ~0x01;
}

uint8_t BLE_UART_InChar()
{
    // Wait until a byte is received (UCRXIFG, bit 0)
    while ((EUSCI_A3->IFG & 0x01) == 0);

    return EUSCI_A3->RXBUF;
}

void BLE_UART_OutChar(uint8_t data)
{
    // Wait until the TX buffer is empty (UCTXIFG, bit 1)
    while ((EUSCI_A3->IFG & 0x02) == 0);

    EUSCI_A3->TXBUF = data;
}

int BLE_UART_InString(char *buffer_pointer, uint16_t buffer_size)
{
    int length = 0;
    char character = BLE_UART_InChar();

    // Keep reading until the line ends
    while (character != LF)
    {
        if (character == BS || character == DEL)
        {
            // Remove the last character if there is one
            if (length)
            {
                buffer_pointer--;
                length--;
                BLE_UART_OutChar(BS);
            }
        }
        else if (character != CR && length < (buffer_size - 1))
        {
            // Store it, leaving room for the null terminator
            *buffer_pointer = character;
            buffer_pointer++;
            length++;
        }

        character = BLE_UART_InChar();
    }

    *buffer_pointer = 0;

    return length;
}

int BLE_UART_InPacket(char *buffer_pointer)
{
    char character;

    // Skip anything until the start of a packet
    do
    {
        character = BLE_UART_InChar();
    } while (character != '!');

    buffer_pointer[0] = character;

    // Read type, button, state and checksum
    for (int i = 1; i < BLE_UART_PACKET_SIZE; i++)
    {
        buffer_pointer[i] = BLE_UART_InChar();
    }

    buffer_pointer[BLE_UART_PACKET_SIZE] = '\0';

    return BLE_UART_PACKET_SIZE;
}

void BLE_UART_OutString(char *pt)
{
    while (*pt)
    {
        BLE_UART_OutChar(*pt);
        pt++;
    }
}

uint8_t Check_BLE_UART_Data(char BLE_UART_Data_Buffer[], char *data_string)
{
    if (strstr(BLE_UART_Data_Buffer, data_string) != NULL)
    {
        return 1;
    }
    else
    {
        return 0;
    }
}

void BLE_UART_Reset()
{
    // Switch to CMD mode
    P1->OUT |= 0x40;
    Clock_Delay1ms(1000);

    // Software reset command
    BLE_UART_OutString("ATZ\r\n");
    Clock_Delay1ms(3000);

    // Back to DATA mode
    P1->OUT &= ~0x40;
}

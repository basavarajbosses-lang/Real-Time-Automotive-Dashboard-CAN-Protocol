/*
 * Node-A (Transmitter) - Real-Time Automotive Dashboard using CAN Protocol
 * -------------------------------------------------------------------------
 * MCU:            NXP LPC2129 (ARM7TDMI-S)
 * CAN Transceiver: MCP2551 / TJA1050
 * IDE:            Keil uVision, Flash Magic (for flashing)
 *
 * Role:
 *   Node-A reads vehicle inputs and transmits them as CAN messages
 *   over the CAN bus to Node-B, which decodes and displays them on
 *   an LCD.
 *
 * Inputs:
 *   - Switch-1 -> Left Indicator
 *   - Switch-2 -> Headlight
 *   - Switch-3 -> Right Indicator
 *   - MCP9700 Temperature Sensor -> AIN1 (ADC channel 1)
 *   - RM065 Potentiometer (speed control) -> AIN2 (ADC channel 2)
 *
 * CAN Message Format (ID 0x100), 4 data bytes:
 *   Byte 0: Speed        (0-100 KMPH)
 *   Byte 1: Temperature  (deg C)
 *   Byte 2: Switch status bitmask
 *             bit0 = Left Indicator
 *             bit1 = Headlight
 *             bit2 = Right Indicator
 */

#include <LPC21xx.H>

// ---------- Switch pins (GPIO Port 0) ----------
#define SW_LEFT_INDICATOR   (1 << 16)
#define SW_HEADLIGHT        (1 << 17)
#define SW_RIGHT_INDICATOR  (1 << 18)

#define CAN_MSG_ID   0x100

// ---------- Function prototypes ----------
void delay_ms(unsigned int ms);
void ADC_Init(void);
unsigned int ADC_Read(unsigned char channel);
void CAN_Init(void);
void CAN_SendMessage(unsigned int id, unsigned char *data, unsigned char len);
unsigned char Read_Switch_Status(void);
unsigned char Map_ADC_To_Speed(unsigned int adcValue);
signed char Map_ADC_To_Temperature(unsigned int adcValue);

int main(void) {
    unsigned char canData[4];
    unsigned int rawTemp, rawSpeed;

    // Configure switch pins as inputs (Port 0)
    IO0DIR &= ~(SW_LEFT_INDICATOR | SW_HEADLIGHT | SW_RIGHT_INDICATOR);

    ADC_Init();
    CAN_Init();

    while (1) {
        rawSpeed = ADC_Read(2);   // RM065 potentiometer on AIN2
        rawTemp  = ADC_Read(1);   // MCP9700 on AIN1

        canData[0] = Map_ADC_To_Speed(rawSpeed);
        canData[1] = (unsigned char) Map_ADC_To_Temperature(rawTemp);
        canData[2] = Read_Switch_Status();
        canData[3] = 0x00; // reserved / future use

        CAN_SendMessage(CAN_MSG_ID, canData, 4);

        delay_ms(100); // ~10 Hz update rate
    }
}

// ---------- Switch status bitmask ----------
unsigned char Read_Switch_Status(void) {
    unsigned char status = 0;

    if (IO0PIN & SW_LEFT_INDICATOR)  status |= (1 << 0);
    if (IO0PIN & SW_HEADLIGHT)       status |= (1 << 1);
    if (IO0PIN & SW_RIGHT_INDICATOR) status |= (1 << 2);

    return status;
}

// ---------- ADC ----------
void ADC_Init(void) {
    PINSEL1 |= (1 << 20); // AIN1 - P0.26 alt function (device-specific pin mux)
    PINSEL1 |= (1 << 22); // AIN2 - P0.27 alt function
    AD0CR = (1 << 1) | (1 << 2) | (4 << 8) | (1 << 21); // channels 1 & 2, PCLK/4, enable
}

unsigned int ADC_Read(unsigned char channel) {
    unsigned int result;

    AD0CR &= ~0xFF;             // clear channel select bits
    AD0CR |= (1 << channel);    // select channel
    AD0CR |= (1 << 24);         // start conversion

    while (!(AD0DR & (1 << 31))); // wait for DONE bit

    result = (AD0DR >> 6) & 0x3FF; // 10-bit result
    return result;
}

// ---------- Scaling helpers ----------
unsigned char Map_ADC_To_Speed(unsigned int adcValue) {
    // 10-bit ADC (0-1023) mapped to 0-100 KMPH
    return (unsigned char) ((adcValue * 100UL) / 1023UL);
}

signed char Map_ADC_To_Temperature(unsigned int adcValue) {
    // MCP9700: Vout = 500mV + 10mV/°C, Vref = 3.3V, 10-bit ADC
    unsigned int millivolts = (adcValue * 3300UL) / 1023UL;
    return (signed char) ((millivolts - 500) / 10);
}

// ---------- CAN ----------
void CAN_Init(void) {
    CAN1MOD = 1;          // reset mode to configure
    CAN1IER = 0;          // disable interrupts (polling mode)
    CAN1BTR = 0x001C001D; // 125 kbps for 60 MHz PCLK (typical Keil example value)
    CAN1MOD = 0;          // enable normal operating mode
}

void CAN_SendMessage(unsigned int id, unsigned char *data, unsigned char len) {
    CAN1TFI1 = (len << 16);      // data length code
    CAN1TID1 = id;               // standard 11-bit identifier
    CAN1TDA1 = (data[0]) | (data[1] << 8) | (data[2] << 16) | (data[3] << 24);

    CAN1CMR = 0x21; // select Tx Buffer1 + request transmission
    while (!(CAN1SR & 0x00000004)); // wait until Tx Buffer1 released
}

// ---------- Delay ----------
void delay_ms(unsigned int ms) {
    unsigned int i, j;
    for (i = 0; i < ms; i++)
        for (j = 0; j < 6000; j++); // approximate loop delay, tune per clock speed
}

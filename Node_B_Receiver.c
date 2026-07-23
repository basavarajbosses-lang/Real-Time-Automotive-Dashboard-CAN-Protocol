/*
 * Node-B (Receiver) - Real-Time Automotive Dashboard using CAN Protocol
 * -------------------------------------------------------------------------
 * MCU:            NXP LPC2129 (ARM7TDMI-S)
 * CAN Transceiver: MCP2551 / TJA1050
 * Display:        16x2 LCD (GPIO mode, P1.17-P1.23)
 * IDE:            Keil uVision, Flash Magic (for flashing)
 *
 * Role:
 *   Node-B receives CAN messages sent by Node-A (ID 0x100),
 *   decodes speed, temperature, and indicator/headlight status,
 *   and displays them in real time on a 16x2 LCD.
 *
 * LCD Pin Mapping (example, GPIO Port 1):
 *   RS  -> P1.17      EN  -> P1.18
 *   D4  -> P1.19      D5  -> P1.20
 *   D6  -> P1.21      D7  -> P1.22
 *   (P1.23 reserved / backlight control, per project wiring)
 */

#include <LPC21xx.H>
#include <stdio.h>

#define CAN_MSG_ID   0x100

#define LCD_RS  (1 << 17)
#define LCD_EN  (1 << 18)
#define LCD_D4  (1 << 19)
#define LCD_D5  (1 << 20)
#define LCD_D6  (1 << 21)
#define LCD_D7  (1 << 22)

// ---------- Function prototypes ----------
void delay_ms(unsigned int ms);
void CAN_Init(void);
unsigned char CAN_ReceiveMessage(unsigned int *id, unsigned char *data);
void LCD_Init(void);
void LCD_Command(unsigned char cmd);
void LCD_Data(unsigned char data);
void LCD_Write4Bits(unsigned char nibble, unsigned char isData);
void LCD_SetCursor(unsigned char row, unsigned char col);
void LCD_Print(char *str);
void Display_Dashboard(unsigned char speed, signed char temp, unsigned char switches);

int main(void) {
    unsigned int rxId;
    unsigned char rxData[4];

    IO1DIR |= (LCD_RS | LCD_EN | LCD_D4 | LCD_D5 | LCD_D6 | LCD_D7);

    CAN_Init();
    LCD_Init();

    LCD_SetCursor(0, 0);
    LCD_Print("Dashboard Ready");
    delay_ms(1000);
    LCD_Command(0x01); // clear display

    while (1) {
        if (CAN_ReceiveMessage(&rxId, rxData)) {
            if (rxId == CAN_MSG_ID) {
                Display_Dashboard(rxData[0], (signed char) rxData[1], rxData[2]);
            }
        }
    }
}

// ---------- CAN ----------
void CAN_Init(void) {
    CAN1MOD = 1;
    CAN1IER = 0;          // polling mode
    CAN1BTR = 0x001C001D; // 125 kbps for 60 MHz PCLK (matches Node-A)
    CAN1MOD = 0;
}

unsigned char CAN_ReceiveMessage(unsigned int *id, unsigned char *data) {
    if (CAN1SR & 0x00000001) { // Receive Buffer status bit
        *id = CAN1RID & 0x7FF;
        data[0] = (CAN1RDA >> 0)  & 0xFF;
        data[1] = (CAN1RDA >> 8)  & 0xFF;
        data[2] = (CAN1RDA >> 16) & 0xFF;
        data[3] = (CAN1RDA >> 24) & 0xFF;

        CAN1CMR = 0x04; // release receive buffer
        return 1;
    }
    return 0;
}

// ---------- Dashboard rendering ----------
void Display_Dashboard(unsigned char speed, signed char temp, unsigned char switches) {
    char line1[17];
    char line2[17];

    sprintf(line1, "Spd:%3dKMPH T:%2dC", speed, temp); // note: exceeds 16 chars, see README
    sprintf(line2, "%s %s %s",
            (switches & 0x01) ? "<-" : "  ",
            (switches & 0x02) ? "HL" : "  ",
            (switches & 0x04) ? "->" : "  ");

    LCD_SetCursor(0, 0);
    LCD_Print(line1);
    LCD_SetCursor(1, 0);
    LCD_Print(line2);
}

// ---------- LCD (4-bit mode, GPIO bit-banged) ----------
void LCD_Init(void) {
    delay_ms(20);
    LCD_Write4Bits(0x03, 0);
    delay_ms(5);
    LCD_Write4Bits(0x03, 0);
    delay_ms(1);
    LCD_Write4Bits(0x03, 0);
    LCD_Write4Bits(0x02, 0); // 4-bit mode

    LCD_Command(0x28); // 2 lines, 5x8 font
    LCD_Command(0x0C); // display on, cursor off
    LCD_Command(0x06); // increment cursor
    LCD_Command(0x01); // clear display
    delay_ms(2);
}

void LCD_Write4Bits(unsigned char nibble, unsigned char isData) {
    IO1CLR = LCD_D4 | LCD_D5 | LCD_D6 | LCD_D7 | LCD_RS;

    if (isData) IO1SET = LCD_RS;
    if (nibble & 0x01) IO1SET = LCD_D4;
    if (nibble & 0x02) IO1SET = LCD_D5;
    if (nibble & 0x04) IO1SET = LCD_D6;
    if (nibble & 0x08) IO1SET = LCD_D7;

    IO1SET = LCD_EN;
    delay_ms(1);
    IO1CLR = LCD_EN;
    delay_ms(1);
}

void LCD_Command(unsigned char cmd) {
    LCD_Write4Bits(cmd >> 4, 0);
    LCD_Write4Bits(cmd & 0x0F, 0);
    delay_ms(2);
}

void LCD_Data(unsigned char data) {
    LCD_Write4Bits(data >> 4, 1);
    LCD_Write4Bits(data & 0x0F, 1);
    delay_ms(2);
}

void LCD_SetCursor(unsigned char row, unsigned char col) {
    unsigned char address = (row == 0) ? (0x80 + col) : (0xC0 + col);
    LCD_Command(address);
}

void LCD_Print(char *str) {
    while (*str) {
        LCD_Data((unsigned char) *str);
        str++;
    }
}

// ---------- Delay ----------
void delay_ms(unsigned int ms) {
    unsigned int i, j;
    for (i = 0; i < ms; i++)
        for (j = 0; j < 6000; j++); // approximate loop delay, tune per clock speed
}

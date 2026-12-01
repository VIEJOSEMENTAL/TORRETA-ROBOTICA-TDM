#include <xc.h>
#include "lcd.h"

#define _XTAL_FREQ 20000000UL

static void LCD_Nibble(unsigned char nibble) {
    LATD = (LATD & 0x0F) | (unsigned char)(nibble << 4);
    LATDbits.LATD1 = 1;
    __delay_us(1);
    LATDbits.LATD1 = 0;
    __delay_us(1);
}

static void LCD_Byte(unsigned char value) {
    LCD_Nibble(value >> 4);
    LCD_Nibble(value & 0x0F);
    __delay_us(45);
}

void Lcd_Cmd(unsigned char cmd) {
    LATDbits.LATD0 = 0;
    LCD_Byte(cmd);
    if (cmd <= 2) __delay_ms(2);
}

void Lcd_Init(void) {
    __delay_ms(25);
    LCD_Nibble(3);
    __delay_ms(5);
    LCD_Nibble(3);
    __delay_us(150);
    LCD_Nibble(3);
    __delay_us(150);
    LCD_Nibble(2);
    __delay_us(150);
    Lcd_Cmd(0x28);
    Lcd_Cmd(0x0C);
    Lcd_Cmd(0x06);
}

void Lcd_Out(unsigned char row, unsigned char col, const char *value) {
    Lcd_Cmd((unsigned char)((row == 1 ? 0x80 : 0xC0) + col - 1));
    LATDbits.LATD0 = 1;
    while (*value) LCD_Byte((unsigned char)*value++);
}


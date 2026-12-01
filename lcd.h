#ifndef LCD_H
#define LCD_H

/* LCD compatible con HD44780 en modo de cuatro bits. */
#define LCD_CLEAR 0x01
#define LCD_CURSOR_OFF 0x0C

void Lcd_Init(void);
void Lcd_Cmd(unsigned char cmd);
void Lcd_Out(unsigned char row, unsigned char col, const char *value);

#endif

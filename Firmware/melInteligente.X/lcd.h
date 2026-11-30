#ifndef LCD_H
#define	LCD_H

/*
 * Funcoes de LCD HD44780 (4 bits) - baseadas nas funcoes da electroSome.
 *
 * Aqui ficam SO os prototipos. As implementacoes estao em lcd.c.
 * Os pinos (RS, EN, D4..D7) e o _XTAL_FREQ vem de config.h.
 */

void Lcd_Port(char a);
void Lcd_Cmd(char a);
void Lcd_Clear(void);
void Lcd_Set_Cursor(char a, char b);
void Lcd_Init(void);
void Lcd_Write_Char(char a);
void Lcd_Write_String(char *a);
void Lcd_Shift_Right(void);
void Lcd_Shift_Left(void);

#endif	/* LCD_H */
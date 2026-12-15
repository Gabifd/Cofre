/*
 * lcd_msg.h
 *
 * Created: 12/12/2026 20:28:05
 *  Author: Gabrieli
 */ 

//Header/cabeçalho
//Declaração funções para da tela LCD

#ifndef LCD_MSG_H_
#define LCD_MSG_H_
#include <stdint.h>

//Driver do LCD Manu: implementadas na mais. No header para .c usa-las
void LCD_command(uint8_t pCommand);
void LCD_writeChar(char pChar);
void LCD_writeString(const char *pString);
void LCD_clear(void);
void LCD_setCursor(uint8_t pRow, uint8_t pColumn);


// Telas e/ ouoperações de exibição
void LCD_writeLine(uint8_t pRow, const char *pText);
void LCD_updateClock();
void LCD_showEnterPassword(const uint8_t *pDigits, uint8_t pCount);
void LCD_showCorrectPassword();
void LCD_showWrongPassword();
void LCD_showSafeLocked();
void LCD_showOpen();
void LCD_showAttemptsLeft(uint8_t pRemaining);
void LCD_showLocked(uint8_t pSeconds);
void LCD_showAdjustTime();

#endif
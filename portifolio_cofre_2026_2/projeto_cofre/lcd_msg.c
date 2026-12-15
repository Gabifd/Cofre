/*
 * lcd_msg.c
 *
 * Created: 12/12/2026 20:35:34
 *  Author: Gabrieli
 */ 

#include <xc.h>
#include "lcd_msg.h"
#include "clock.h"

#define LCD_COLUMNS         16
#define LCD_CLOCK_COLUMN    11
#define LCD_MAX_DIGITS      6

static uint8_t gShownHours   = 255;
static uint8_t gShownMinutes = 255;

// FUNCOES AUXILIARES

void LCD_writeLine(uint8_t pRow, const char *pText){
	uint8_t tColumn=0;
	
	LCD_setCursor(pRow, 0);
	while(*pText && tColumn <LCD_COLUMNS){
		LCD_writeChar(*pText);
		pText++;
		tColumn++;
	}
	while(tColumn < LCD_COLUMNS){
		LCD_writeChar(' ');
		tColumn++;
	}
}

//Converter os dígitos de 0 a 9 em texto

static void LCD_digitsToText(const uint8_t *pDigits, uint8_t pCount, char *pText){
	uint8_t i;
	
	for(i=0; i< pCount && i< LCD_MAX_DIGITS; i++){
		pText[i] = '0' + pDigits[i];
	}
	pText[i] = '\0';
}

//Atualizar hora e minuto
void LCD_updateClock(){
	uint8_t tHours= CLOCK_getHours();
	uint8_t tMinutes= CLOCK_getMinutes();

	if(tHours == gShownHours && tMinutes == gShownMinutes){
		return;
	}
	gShownHours   = tHours;
	gShownMinutes = tMinutes;

	LCD_setCursor(1, LCD_CLOCK_COLUMN);
	LCD_writeChar('0' + tHours /10);
	LCD_writeChar('0' + tHours %10);
	LCD_writeChar(':');
	LCD_writeChar('0' + tMinutes /10);
	LCD_writeChar('0' + tMinutes % 10);
}

//Tela padrão
static void LCD_showScreen(const char *pMessage, const char *pLeftText){
	uint8_t tColumn = 0;

	LCD_writeLine(0, pMessage);
	LCD_setCursor(1, 0);
	
	while(*pLeftText && tColumn < LCD_CLOCK_COLUMN) {
		LCD_writeChar(*pLeftText);
		pLeftText++;
		tColumn++;
	}
	while(tColumn < LCD_CLOCK_COLUMN) {
		LCD_writeChar(' ');
		tColumn++;
	}
	gShownHours= 255;                 
	LCD_updateClock();
}

//telas
void LCD_showEnterPassword(const uint8_t *pDigits, uint8_t pCount){
	char tText[LCD_MAX_DIGITS + 1];

	LCD_clear();

	LCD_digitsToText(pDigits, pCount, tText);
	LCD_showScreen("Inserir Senha", tText);
}

void LCD_showCorrectPassword(){
	LCD_showScreen("Senha correta", "");
}

void LCD_showWrongPassword() {
	LCD_showScreen("Senha incorreta", "");
}

void LCD_showAttemptsLeft(uint8_t pRemaining){
	LCD_writeLine(0, "Tentativas");

	LCD_setCursor(1, 0);
	LCD_writeString("restantes: ");
	LCD_writeChar('0' + pRemaining);
	LCD_writeString("    ");
}

void LCD_showLocked(uint8_t pSeconds){
	uint8_t tColumns =0;

	LCD_writeLine(0, "Teclado Bloq.");
	LCD_setCursor(1, 0);
	LCD_writeString("por ");
	tColumns = 4;
	if(pSeconds >= 10) {
		LCD_writeChar('0' + pSeconds / 10);
		tColumns++;
	}
	LCD_writeChar('0' + pSeconds %10);
	tColumns++;
	LCD_writeString(" segundos");
	tColumns += 9;
	while(tColumns < LCD_COLUMNS) {
		LCD_writeChar(' ');
		tColumns++;
	}
}

void LCD_showSafeLocked(){
	LCD_writeLine(0, "Cofre travado");
	LCD_writeLine(1, "");
}

void LCD_showOpen() {
	LCD_showScreen("Cofre aberto", "");
}

void LCD_showAdjustTime(){
	LCD_showScreen("Ajustar hora", "B:h D:min");
}
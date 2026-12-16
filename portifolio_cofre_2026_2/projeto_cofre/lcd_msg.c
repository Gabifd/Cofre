/*
 * lcd_msg.c
 *
 * Created: 12/12/2026 20:35:34
 *  Author: Gabrieli
 */ 

//Implementação das mensagens, organização das 16 exibição da hora

#include <xc.h> 
#include "lcd_msg.h"
#include "clock.h"

#define LCD_COLUMNS         16									//Quantidade
#define LCD_CLOCK_COLUMN    11									//Inicial
#define LCD_MAX_DIGITS      6									//Maximo senha
    
static uint8_t gShownHours   = 255;								//acessivel apenas nesse arquivo
static uint8_t gShownMinutes = 255;								//255 não valido para o relogio -> Hh atual != 255= força exibição

// FUNCOES AUXILIARES

void LCD_writeLine(uint8_t pRow, const char *pText){			//Usado em LCD_showScreen, LCD_showAttemptsLeft, LCD_showLocked e LCD_showSafeLocked
	uint8_t tColumn=0;											//Contador de colunas
	LCD_setCursor(pRow, 0);										//Cursor no inicio
	
	while(*pText && tColumn <LCD_COLUMNS){						//Há caracteres e n° col. escritas < 16
		LCD_writeChar(*pText);									//Escreve car., avança cursor, incrementa coluna
		pText++;
		tColumn++;
	}
	while(tColumn < LCD_COLUMNS){								//restante espaços com ' '
		LCD_writeChar(' ');
		tColumn++;
	}
}

//Converter os dígitos de 0 a 9 em texto (num. e caracter -> representações diferentes na memória)

static void LCD_digitsToText(const uint8_t *pDigits, uint8_t pCount, char *pText){		//PONTEIRO vet dos n° digitados(gInputPassword), n° de digitos a convert., vetor com n° convert.
	uint8_t i;
	
	for(i=0; i< pCount && i< LCD_MAX_DIGITS; i++){
		pText[i] = '0' + pDigits[i];							//usa-se a tabela ASCII: 0=48, se pDigit=2, dá 50 que representa o 2
	}
	pText[i] = '\0';
}


//Atualizar hora e minuto

void LCD_updateClock(){
	uint8_t tHours= CLOCK_getHours();
	uint8_t tMinutes= CLOCK_getMinutes();

	if(tHours == gShownHours && tMinutes == gShownMinutes){		//hh não é mostrada repetidamente cada vez que o programa chama a função se a hh do clock é igual
		return;
	}
	
	gShownHours   = tHours;										//Atualização dos valores armazenados
	gShownMinutes = tMinutes;

	LCD_setCursor(1, LCD_CLOCK_COLUMN);							//Linha 2, coluna 11
	LCD_writeChar('0' + tHours /10);							//Resul. divisão inteira -> 1° dig.
	LCD_writeChar('0' + tHours %10);							//Resto div. -> 2° dig.
	LCD_writeChar(':');
	LCD_writeChar('0' + tMinutes /10);
	LCD_writeChar('0' + tMinutes % 10);
}

//Tela padrão genérica
static void LCD_showScreen(const char *pMessage, const char *pLeftText){		//	Text 1° linha, Text<-2° linha (LCD_showEnterPassword, LCD_showCorrectPassword, LCD_showWrongPassword, e outras)
	uint8_t tColumn = 0;

	LCD_writeLine(0, pMessage);
	LCD_setCursor(1, 0);
	
	while(*pLeftText && tColumn < LCD_CLOCK_COLUMN) {							//Limitado a 11 carac.
		LCD_writeChar(*pLeftText);												
		pLeftText++;
		tColumn++;
	}
	while(tColumn < LCD_CLOCK_COLUMN) {
		LCD_writeChar(' ');
		tColumn++;
	}
	gShownHours= 255;															//Força atualização relógio
	LCD_updateClock();
}

//telas

//Digitação senha
void LCD_showEnterPassword(const uint8_t *pDigits, uint8_t pCount){	
	char tText[LCD_MAX_DIGITS + 1];												//vet de char com 6+1 posições

	LCD_clear();

	LCD_digitsToText(pDigits, pCount, tText);
	LCD_showScreen("Inserir Senha", tText);
}

void LCD_showCorrectPassword(){
	LCD_showScreen("Senha correta", "");				//Linha inferior ' ' e hhora
}

void LCD_showWrongPassword() {
	LCD_showScreen("Senha incorreta", "");
}

void LCD_showAttemptsLeft(uint8_t pRemaining){			//Função na main STATE_Verifica()
	LCD_writeLine(0, "Tentativas");

	LCD_setCursor(1, 0);
	LCD_writeString("restantes: ");
	LCD_writeChar('0' + pRemaining);
	LCD_writeString("    ");
}

void LCD_showLocked(uint8_t pSeconds){					//Mostra contagem regressiva
	uint8_t tColumns =0;

	LCD_writeLine(0, "Teclado Bloq.");
	LCD_setCursor(1, 0);
	LCD_writeString("por ");
	tColumns = 4;
	if(pSeconds >= 10) {								//Evita mostrar 0 desnecessário antes de n°<10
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
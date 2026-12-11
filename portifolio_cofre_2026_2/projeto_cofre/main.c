/*
 * main.c
 *
 * Created: 11/26/2026 11:05:19 AM
 *  Author: Manuelly Jurck
 *			Gabrieli Felipon
 *
 * //////////////////////////////////////////////////////////////// Projeto de Implementação//////////////////////////////////////////////////////////////
 * Objetivo: Implementar um sistema de "cofre" com senha numérica de 6 dígitos utilizando o teclado4x4 e o display 16x2 como saída de dados para o usuário.
 *
 *
 */ 

#define F_CPU 16000000

#include <xc.h>
#include <util/delay.h>

//-----------------------------------------
// DEFINICOES
//-----------------------------------------

#define PASSWORD_SIZE 6

#define KEY_DELETE 13
#define KEY_ENTER  14
#define NO_KEY     255

// Mapeamento do teclado
const uint8_t gKeypad[4][4] =
{
	{1,  2,  3, 10},
	{4,  5,  6, 11},
	{7,  8,  9, 12},
	{13, 0, 14, 15}
};



//-----------------------------------------
// CONFIGURACAO DOS GPIO
//-----------------------------------------

void GPIO_config(void)
{
	// PC0 a PC3 como entradas inicialmente
	DDRC &= ~(1 << DDC0);
	DDRC &= ~(1 << DDC1);
	DDRC &= ~(1 << DDC2);
	DDRC &= ~(1 << DDC3);

	// Pull-ups internos desabilitados
	PORTC &= ~(1 << PORTC0);
	PORTC &= ~(1 << PORTC1);
	PORTC &= ~(1 << PORTC2);
	PORTC &= ~(1 << PORTC3);

	// PB0 a PB3 como entradas
	DDRB &= ~(1 << DDB0);
	DDRB &= ~(1 << DDB1);
	DDRB &= ~(1 << DDB2);
	DDRB &= ~(1 << DDB3);

	// Pull-ups internos desabilitados
	// O circuito possui pull-ups externos
	PORTB &= ~(1 << PORTB0);
	PORTB &= ~(1 << PORTB1);
	PORTB &= ~(1 << PORTB2);
	PORTB &= ~(1 << PORTB3);

	// PD0 e PD1 como saidas para LEDs
	DDRD |= (1 << DDD0);
	DDRD |= (1 << DDD1);

	// LEDs apagados
	PORTD &= ~(1 << PORTD0);
	PORTD &= ~(1 << PORTD1);
}



//-----------------------------------------
// LEITURA DO TECLADO
//-----------------------------------------

uint8_t KEYPAD_read(void)
{
	uint8_t tColumns;

	for (uint8_t row = 0; row < 4; row++)
	{
		// Todas as linhas como entradas
		DDRC &= ~(1 << DDC0);
		DDRC &= ~(1 << DDC1);
		DDRC &= ~(1 << DDC2);
		DDRC &= ~(1 << DDC3);

		// Seleciona uma linha como saida
		if (row == 0)
		DDRC |= (1 << DDC0);

		else if (row == 1)
		DDRC |= (1 << DDC1);

		else if (row == 2)
		DDRC |= (1 << DDC2);

		else
		DDRC |= (1 << DDC3);

		// Linha selecionada em nivel baixo
		PORTC &= ~(1 << PORTC0);
		PORTC &= ~(1 << PORTC1);
		PORTC &= ~(1 << PORTC2);
		PORTC &= ~(1 << PORTC3);

		_delay_us(10);
		
		// Leitura das colunas
		tColumns = PINB;

		if (!(tColumns & (1 << PINB0)))
		{
			DDRC &= ~(1 << DDC0);
			DDRC &= ~(1 << DDC1);
			DDRC &= ~(1 << DDC2);
			DDRC &= ~(1 << DDC3);
			
			return gKeypad[row][0];
		}

		if (!(tColumns & (1 << PINB1)))
		{
			DDRC &= ~(1 << DDC0);
			DDRC &= ~(1 << DDC1);
			DDRC &= ~(1 << DDC2);
			DDRC &= ~(1 << DDC3);
			
			return gKeypad[row][1];
		}

		if (!(tColumns & (1 << PINB2)))
		{
			DDRC &= ~(1 << DDC0);
			DDRC &= ~(1 << DDC1);
			DDRC &= ~(1 << DDC2);
			DDRC &= ~(1 << DDC3);

			return gKeypad[row][2];
		}

		if (!(tColumns & (1 << PINB3)))
		{
			DDRC &= ~(1 << DDC0);
			DDRC &= ~(1 << DDC1);
			DDRC &= ~(1 << DDC2);
			DDRC &= ~(1 << DDC3);

			return gKeypad[row][3];
		}
	}

	// Todas as linhas em alta impedancia
	DDRC &= ~(1 << DDC0);
	DDRC &= ~(1 << DDC1);
	DDRC &= ~(1 << DDC2);
	DDRC &= ~(1 << DDC3);

	return NO_KEY;
}


int main(void)
{
    while(1)
    {
        //TODO:: Please write your application code 
    }
}


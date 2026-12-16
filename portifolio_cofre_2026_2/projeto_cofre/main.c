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
#include <stdint.h>
#include <util/delay.h>
#include "lcd_msg.h"
#include <avr/interrupt.h>
#include "clock.h"
#include <avr/eeprom.h> // Biblioteca que permite o cadastro da senha direto na EEPROM

/* Funções da biblioteca EEPROM
eeprom_read_byte()	Lê um byte
eeprom_update_byte()	Atualiza um byte
eeprom_read_block()	Lê um conjunto de bytes
eeprom_update_block()	Atualiza um conjunto de bytes
*/

//-----------------------------------------
// DEFINICOES
//-----------------------------------------

#define PASSWORD_SIZE 6

#define KEY_DELETE 13 //Tecla E
#define KEY_ENTER  14 //Tecla F
#define NO_KEY     255
#define KEY_CHANGE 10  // Tecla A: alterar senha
#define KEY_CANCEL 15  // Tecla C: cancelar operação
#define KEY_HOUR_UP 11  //Soma 1 hora no ajuste de tempo
#define KEY_MIN_UP 12  //Soma 1 minuto no ajuste de tempo
#define KEY_ADJUST_TIME 15  //

// Pinos do LCD
#define LCD_RS PD2
#define LCD_E  PD3

//Pino Buzzer
#define BUZZER_PIN PB4

// Define o maximo de tentativas (3) de digitar a senha 
#define MAX_ATTEMPTS 3

// Define bloquei de 30s caso 3 tentativas sejam atingidas (senha incorreta)
#define LOCK_TIME 30

//Estados da máquina de estados do cofre
typedef enum {				//Define constantes para operações
	STATE_ENTRADA,          // Aguarda digitar, deletar e/ou confirmar a senha
	STATE_VERIFICA,         // Conferindo a senha
	STATE_ABERTO,           // Cofre aberto: fechar ou alterar senha
	STATE_NOVA_SENHA,       // Digitando uma senha nova
	STATE_TRAVADO,          // Teclado bloqueado após 3 tentativas
	STATE_AJUSTE_HORA       // Ajustando o relógio
} SystemState;				//Tipo variavel

SystemState gState = STATE_ENTRADA;				//Guarda estado sistema

//Declara variavel que armazena a quantidade de tentativas (senha incorreta)
uint8_t gInvalidAttempts = 0;


//--------Definições para EEPROM-----------//

// Senha armazenada na EEPROM
uint8_t EEMEM gEepromPassword[PASSWORD_SIZE];

// Identificador para verificar se a EEPROM foi inicializada
uint8_t EEMEM gEepromMarker;

#define EEPROM_MARKER 0xA5 //Valor de comparação que verifica se EPROM foi inicializada (TRUE = INICIALIZADA; FALSE  = NÃO INICIALIZADA)


// Senha cadastrada
//uint8_t gPassword[PASSWORD_SIZE] = {1, 2, 3, 4, 5, 6};
uint8_t gPassword[PASSWORD_SIZE];

// Senha digitada
uint8_t gInputPassword[PASSWORD_SIZE];

uint8_t gPasswordCounter = 0; //Conta a quantidade de carcteres da senha já foram inseridos


// Mapeamento do teclado
const uint8_t gKeypad[4][4] =
{
	{1,  2,  3, 10},
	{4,  5,  6, 11},
	{7,  8,  9, 12},
	{13, 0, 14, 15}
};

//-----------------------------------------
// EEPROM - Função carrega senha da EEPROM para RAM - Isso permite que a senha fique armazenada mesmo quando o mic é desligado
//-----------------------------------------

void PASSWORD_load(void)
{
	uint8_t tValid = 1;  //Dados validos??

	// Verifica se a EEPROM já foi inicializada -> Valor de gEepromMarker diferente EEPROM_MARKER (valor padrão) então valor invalido.
	if (eeprom_read_byte(&gEepromMarker) != EEPROM_MARKER) //eeeprom_read_byte -> função leitura do byte da EPROM; &gEepromMarker -> Endereço da variavel  gEepromMarker na EPROM
	{
		tValid = 0;
	}
	else
	{
		// eeprom_read_block Carrega a senha da EEPROM para a RAM 
		eeprom_read_block(
		gPassword, //Endereço da variavel na RAM que recebe a senha
		gEepromPassword, //Endereço inicial dos dados na EPROM
		PASSWORD_SIZE //Quantidade de bytes que serão copiados
		);

		// Verifica se todos os valores são dígitos válidos (senha cotem valor de 1 a 9 apenas)
		for (uint8_t i = 0; i < PASSWORD_SIZE; i++)
		{
			if (gPassword[i] > 9)
			{
				tValid = 0;
				break;
			}
		}
	}

	// Se a EEPROM não estiver inicializada ou tiver dados inválidos
	if (!tValid)
	{
		uint8_t tDefaultPassword[PASSWORD_SIZE] = {1, 2, 3, 4, 5, 6}; //Por padrão a senha inicial é 123456

		for (uint8_t i = 0; i < PASSWORD_SIZE; i++)
		{
			gPassword[i] = tDefaultPassword[i]; // Copia a senha padão para a variavel da RAM
		}

		eeprom_update_block( //Atualiza o valor da RAM na EPROM
		gPassword, //Endereço RAM
		gEepromPassword, //Endereço EPROM
		PASSWORD_SIZE //Quantidade de bytes que serão copiados
		);

		//Grava byte na memoria EPROM (Eprom já inicializada)
		eeprom_update_byte(&gEepromMarker, EEPROM_MARKER); // eeprom_update_byte(endereco, valor);
	}
}

//-----------------------------------------
// LCD - ENVIO DE 4 BITS
//-----------------------------------------

void LCD_write4bits(uint8_t pData) // recebe 8 bits mas trabalha apenas com os 4bits inferiores
{
	// Limpa os pinos D4, D5, D6 e D7 - Qualquer residuo de informação é limpado
	PORTD &= ~(1 << PORTD4);
	PORTD &= ~(1 << PORTD5);
	PORTD &= ~(1 << PORTD6);
	PORTD &= ~(1 << PORTD7);

	// Envia o bit 0 para D4
	if (pData & 0x01) //se bit 0 de pData for 1 coloca o PD4 em 1 (assim funciona a transmissão)
	PORTD |= (1 << PORTD4);

	// Envia o bit 1 para D5
	if (pData & 0x02)
	PORTD |= (1 << PORTD5);

	// Envia o bit 2 para D6
	if (pData & 0x04)
	PORTD |= (1 << PORTD6);

	// Envia o bit 3 para D7
	if (pData & 0x08)
	PORTD |= (1 << PORTD7);

	// Pulso no pino Enable
	PORTD |= (1 << LCD_E);
	_delay_us(1);

	PORTD &= ~(1 << LCD_E);
	_delay_us(50);
}


//-----------------------------------------
// LCD - ENVIO DE COMANDOS E CARACTERES
//-----------------------------------------

//Organiza o envio do byte completo (pData: dado ou comando que será enviado ao LCD) (pRS define se é caractere ou dado enviado)
void LCD_send(uint8_t pData, uint8_t pRS) //Ex. LCD_send('A', 1); pRs com caracter
{
	//RS (Register Select) determina como o LCD deve interpretar os dados recebidos.
	// RS = 0: comando - Limpar o display e posicionar cursor
	// RS = 1: caractere -  Letra, numero... para exibir

	if (pRS)
	PORTD |= (1 << LCD_RS);
	else
	PORTD &= ~(1 << LCD_RS);

	// Envia os quatro bits mais significativos - Devido comunicação 4bits
	LCD_write4bits(pData >> 4);

	// Envia os quatro bits menos significativos - Devido comunicação 4bits
	LCD_write4bits(pData & 0x0F);

	if (pData == 0x01 || pData == 0x02) //Verifica se comando corresponde 0x01	Limpar o display; 0x02	Retornar o cursor à posição inicial
	_delay_ms(2); //Espera um pouco pois esses comandos exigem um tempo para serem executados
}


//-----------------------------------------
// LCD - FUNCOES DE UTILIZACAO
//-----------------------------------------

void LCD_command(uint8_t pCommand)
{
	LCD_send(pCommand, 0);
}


void LCD_writeChar(char pChar)
{
	LCD_send(pChar, 1);
}


void LCD_writeString(const char *pString)
{
	while (*pString)
	{
		LCD_writeChar(*pString);
		pString++;
	}
}


void LCD_clear(void)
{
	LCD_command(0x01);
}


void LCD_setCursor(uint8_t pRow, uint8_t pColumn)
{
	if (pRow == 0)
	LCD_command(0x80 + pColumn);
	else
	LCD_command(0xC0 + pColumn);
}


//-----------------------------------------
// LCD - INICIALIZACAO
//-----------------------------------------

void LCD_config(void)
{
	// PD2 a PD7 como saidas
	DDRD |= (1 << DDD2);
	DDRD |= (1 << DDD3);
	DDRD |= (1 << DDD4);
	DDRD |= (1 << DDD5);
	DDRD |= (1 << DDD6);
	DDRD |= (1 << DDD7);

	PORTD &= ~(1 << LCD_RS);
	PORTD &= ~(1 << LCD_E);

	_delay_ms(40);

	// Inicializacao do LCD em modo de 4 bits
	LCD_write4bits(0x03);
	_delay_ms(5);

	LCD_write4bits(0x03);
	_delay_us(150);

	LCD_write4bits(0x03);
	_delay_us(150);

	LCD_write4bits(0x02);

	// Configuracao: 4 bits, duas linhas, matriz 5x8
	LCD_command(0x28);

	// Display ligado, cursor desligado
	LCD_command(0x0C);

	// Incrementa cursor automaticamente
	LCD_command(0x06);

	// Limpa o display
	LCD_clear();
}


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
	
	 // Define o pino Buzzer PB4 como saída
	DDRB |= (1 << DDB4);

	 // Buzzer inicialmente desligado
	PORTB &= ~(1 << BUZZER_PIN);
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

		// Linha selecionada em nivel baixo ( se botão pressionado PBX 0V )
		PORTC &= ~(1 << PORTC0);
		PORTC &= ~(1 << PORTC1);
		PORTC &= ~(1 << PORTC2);
		PORTC &= ~(1 << PORTC3);

		_delay_us(10);
		
		// Leitura das colunas
		tColumns = PINB;

		if (!(tColumns & (1 << PINB0))) //Se PBX em 0V -> coluna selecionada
		{
			// Todas as linhas como entradas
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

	// Todas as linhas em alta impedancia - linhas como entradas
	DDRC &= ~(1 << DDC0);
	DDRC &= ~(1 << DDC1);
	DDRC &= ~(1 << DDC2);
	DDRC &= ~(1 << DDC3);

	return NO_KEY;
}


//-----------------------------------------
// ATUALIZA A SENHA NO LCD
//-----------------------------------------

void LCD_updatePassword(void)
{
	LCD_showEnterPassword(gInputPassword, gPasswordCounter);
}

// [GABI] Substitui a LCD_showAttempts pela LCD_showAttemptsLeft no lcd_msg.c

//-----------------------------------------
// ADICIONA NUMERO
//-----------------------------------------

void PASSWORD_add(uint8_t pNumber)
{
	if (gPasswordCounter < PASSWORD_SIZE)
	{
		gInputPassword[gPasswordCounter] = pNumber;
		gPasswordCounter++;
	}

	LCD_updatePassword();
}


//-----------------------------------------
// APAGA ULTIMO NUMERO
//-----------------------------------------

void PASSWORD_delete(void)
{
	if (gPasswordCounter > 0)
	{
		gPasswordCounter--;

		gInputPassword[gPasswordCounter] = 0;
	}

	LCD_updatePassword();
}


//-----------------------------------------
// LIMPA SENHA
//-----------------------------------------

void PASSWORD_clear(void)
{
	for (uint8_t i = 0; i < PASSWORD_SIZE; i++)
	{
		gInputPassword[i] = 0;
	}

	gPasswordCounter = 0;
}


//-----------------------------------------
// COMPARA SENHAS
//-----------------------------------------

uint8_t PASSWORD_check(void)
{
	if (gPasswordCounter != PASSWORD_SIZE)
	return 0;

	for (uint8_t i = 0; i < PASSWORD_SIZE; i++)
	{
		if (gInputPassword[i] != gPassword[i])
		return 0;
	}

	return 1;
}

//-----------------------------------------
// Função Gera beep do buzzer - recebe duração (ms) a. Tecla pressionada, 1 bip curto b. Senha incorreta, 1 bip longo c. Senha correta, 3 bips curtos
//-----------------------------------------

void BUZZER_beep(uint16_t duration)
{
	PORTB |= (1 << BUZZER_PIN);

	for (uint16_t i = 0; i < duration; i++)
	{
		_delay_ms(1);
	}

	PORTB &= ~(1 << BUZZER_PIN);
}

void BUZZER_beepTriple(void){
	for (uint8_t i = 0; i < 3; i++){
		BUZZER_beep(300);
		_delay_ms(100);
	}
}
//-----------------------------------------
// Bloqueia Programa por 30s depois de 3 tentativas.
//-----------------------------------------

void PASSWORD_lock(void)
{
	for (uint8_t seconds = LOCK_TIME; seconds > 0; seconds--)
	{
		// Tela "Teclado Bloq. / por X segundos" (lcd_msg.c)
		LCD_showLocked(seconds);

		_delay_ms(1000); //Espera 1 segundo
	}

	// Reinicia o contador de tentativas
	gInvalidAttempts = 0;

	PASSWORD_clear();

	LCD_updatePassword();
}



//-----------------------------------------
// Função recebe senha pelo teclado (cadastro)
//-----------------------------------------

uint8_t PASSWORD_readInput(uint8_t *pPassword, const char *pMessage)
{
	uint8_t tKey;
	uint8_t tCounter = 0;

	LCD_clear();
	LCD_setCursor(0, 0);
	LCD_writeString(pMessage);

	LCD_setCursor(1, 0);

	for (uint8_t i = 0; i < PASSWORD_SIZE; i++)
	{
		LCD_writeChar(' ');
	}

	while (1)
	{
		tKey = KEYPAD_read();

		if (tKey != NO_KEY)
		{
			BUZZER_beep(300);
			if (tKey <= 9 && tCounter < PASSWORD_SIZE)
			{
				pPassword[tCounter] = tKey;
				tCounter++;
			}
			else if (tKey == KEY_DELETE && tCounter > 0)
			{
				tCounter--;
			}
			else if (tKey == KEY_CANCEL)
			{
				while (KEYPAD_read() != NO_KEY)
				_delay_ms(10);

				return 0;
			}
			else if (tKey == KEY_ENTER)
			{
				if (tCounter == PASSWORD_SIZE)
				{
					while (KEYPAD_read() != NO_KEY)
					_delay_ms(10);

					return 1;
				}
			}

			// Atualiza a representação da senha
			LCD_setCursor(1, 0);

			for (uint8_t i = 0; i < PASSWORD_SIZE; i++)
			{
				if (i < tCounter)
				LCD_writeChar('*');
				else
				LCD_writeChar(' ');
			}

			while (KEYPAD_read() != NO_KEY)
			_delay_ms(10);

			_delay_ms(30);
		}
	}
}

//-----------------------------------------
// Função altera senha pelo teclado
//-----------------------------------------



void PASSWORD_change(void)
{
	uint8_t tCurrentPassword[PASSWORD_SIZE];
	uint8_t tNewPassword[PASSWORD_SIZE];
	uint8_t tConfirmPassword[PASSWORD_SIZE];

	// Solicita a senha atual
	if (!PASSWORD_readInput(tCurrentPassword, "Senha atual"))
	return;

	// Compara a senha informada com a senha cadastrada
	uint8_t tCorrect = 1;

	for (uint8_t i = 0; i < PASSWORD_SIZE; i++)
	{
		if (tCurrentPassword[i] != gPassword[i])
		{
			tCorrect = 0;
			break;
		}
	}

	if (!tCorrect)
	{
		LCD_clear();
		LCD_writeString("Incorreta");
		_delay_ms(1500);
		return;
	}

	// Solicita a nova senha
	if (!PASSWORD_readInput(tNewPassword, "Nova senha"))
	return;

	// Solicita a confirmação
	if (!PASSWORD_readInput(tConfirmPassword, "Confirme senha"))
	return;

	// Compara a nova senha com a confirmação
	for (uint8_t i = 0; i < PASSWORD_SIZE; i++)
	{
		if (tNewPassword[i] != tConfirmPassword[i])
		{
			LCD_clear();
			LCD_writeString("Diferente");
			_delay_ms(1500);
			return;
		}
	}

	// Atualiza a senha na RAM
	for (uint8_t i = 0; i < PASSWORD_SIZE; i++)
	{
		gPassword[i] = tNewPassword[i];
	}

	// Grava a nova senha na EEPROM
	eeprom_update_block(
	gPassword,
	gEepromPassword,
	PASSWORD_SIZE
	);

	LCD_clear();
	LCD_writeString("Senha alterada");
	_delay_ms(1500);	

	PASSWORD_clear();
}

//Máquina de estados
// ENTRADA     -> digita a senha. ENTER vai para VERIFICA. D vai para AJUSTE_HORA
// VERIFICA    -> correta: ABERTO. Incorreta: tentativas -1 (3 erros: TRAVADO)
// TRAVADO     -> ignora o teclado por LOCK_TIME segundos, depois volta para ENTRADA
// ABERTO      -> A vai para NOVA_SENHA. ENTER fecha o cofre (volta para ENTRADA)
// AJUSTE_HORA -> B soma hora, D soma minuto, G ou ENTER sai


void STATE_handleEntrada(uint8_t pKey){
	if (pKey == KEY_DELETE){							//pKey-> estado da tecla pressionada
		PASSWORD_delete();
	}
	else if (pKey == KEY_ENTER){
		gState = STATE_VERIFICA;						//Altera o estado, verificação por STATE_handleVerifica()
	}
	else if (pKey == KEY_ADJUST_TIME){
		PASSWORD_clear();
		gState = STATE_AJUSTE_HORA;
		LCD_showAdjustTime();
	}
	else if (pKey <= 9){
		PASSWORD_add(pKey);
	}
}

void STATE_handleVerifica(void){
	if (PASSWORD_check()){							//PASSWORD_check()-> V se digitado=senha
		gInvalidAttempts = 0;

		LCD_showCorrectPassword();
		BUZZER_beepTriple();

		PASSWORD_clear();

		gState = STATE_ABERTO;
		LCD_showOpen();
	}
	else{
		gInvalidAttempts++;

		LCD_showWrongPassword();
		BUZZER_beep(900);
		_delay_ms(300);

		PASSWORD_clear();

		if (gInvalidAttempts >= MAX_ATTEMPTS){
			gState = STATE_TRAVADO;
		}
		else{
			LCD_showAttemptsLeft(MAX_ATTEMPTS - gInvalidAttempts);
			_delay_ms(1500);

			gState = STATE_ENTRADA;
			LCD_updatePassword();
		}
	}
}

//Quando cofre já está aberto
void STATE_handleAberto(uint8_t pKey){
	if (pKey == KEY_CHANGE){
		gState = STATE_NOVA_SENHA;

		while (KEYPAD_read() != NO_KEY){
			_delay_ms(10);
		}

		PASSWORD_change();
		PASSWORD_clear();

		gState = STATE_ABERTO;
		LCD_showOpen();
	}
	else if (pKey == KEY_ENTER){

		PASSWORD_clear();
		gState = STATE_ENTRADA;
		LCD_updatePassword();
	}
}

void STATE_handleTravado(void){
	LCD_showSafeLocked();
	_delay_ms(1500);

	PASSWORD_lock();

	gState = STATE_ENTRADA;
	LCD_updatePassword();
}

void STATE_handleAjusteHora(uint8_t pKey){	
	if (pKey == KEY_HOUR_UP){										//Tecla B
		CLOCK_incHour();
	}
	else if (pKey == KEY_MIN_UP){									//Tecla D
		CLOCK_incMin();
	}
	else if (pKey == KEY_ADJUST_TIME || pKey == KEY_ENTER){			//Tecla C ou Enter
		PASSWORD_clear();
		gState = STATE_ENTRADA;
		LCD_updatePassword();
	}
}

//-----------------------------------------
// PROGRAMA PRINCIPAL
//-----------------------------------------

int main(void)
{
	uint8_t tKey;

	GPIO_config();

	LCD_config();
	
	CLOCK_config();
		
	PASSWORD_load();
	
	sei();

	LCD_updatePassword();

	while (1)
	{
		tKey = KEYPAD_read();
		

		if (tKey != NO_KEY)																//NO_KEY=255
		
		{
			BUZZER_beep(300);															// 1 bip curto - Tecla pressionada
			
			switch (gState){
				case STATE_ENTRADA:     STATE_handleEntrada(tKey);    break;
				case STATE_ABERTO:      STATE_handleAberto(tKey);     break;
				case STATE_AJUSTE_HORA: STATE_handleAjusteHora(tKey); break;
				default: break;
			}

			while (KEYPAD_read() != NO_KEY){											//Tecla mantida pressionada não interpretada como varias entradas	
				_delay_ms(10);
			}
			_delay_ms(30);
		}

		if (gState == STATE_VERIFICA){
			STATE_handleVerifica();
		}
		else if (gState == STATE_TRAVADO){
			STATE_handleTravado();
		}
		else{
			LCD_updateClock();
		}
	}
}
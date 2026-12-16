/*
 * clock.c
 *
 * Created: 12/12/2026 15:43:33
 *  Author: Gabrieli
 */ 

//Implementação relógio usando Timer0 e interrupões

#include <xc.h>
#include <avr/interrupt.h>
#include "clock.h"


//Armazenar o tempo contado
										//Volatile pois podem ser modificadas fora do fluxo de execução do programa
volatile uint16_t gMilliseconds=0;		//0 a 999
volatile uint8_t gClockSeconds=0;		//0 a 59
volatile uint8_t gClockMinutes=0;		//0 a 59
volatile uint8_t gClockHours=0;			//0 a 23


ISR(TIMER0_COMPA_vect){					//Interrupção do TIMER0 (comparação bem-sucedida entre o contador do Timer0 e o registrador OCR0A)
	
	gMilliseconds++;
	if(gMilliseconds >=1000){
		gMilliseconds=0;
		gClockSeconds++;
		if(gClockSeconds >= 60){
			gClockSeconds = 0;
			gClockMinutes++;
			if(gClockMinutes>=60){
				gClockMinutes=0;
				gClockHours ++;
				if(gClockHours>=24){
					gClockHours=0;
				}
			}
		}
	}
} 

void CLOCK_config(){
	TCCR0A=(1<<WGM01)|(0<<WGM00);							//WGM -> Modo CTC (contador reinicia ao atingir o valor OCR0A)
	TCCR0B=(0<<WGM02)|(0<<CS02)|(1<<CS01)|(1<<CS00);		//CS0 -> Prescaler em 64:  ftimer = F_CPU/prescaler: 250k pulsos/sec
	OCR0A = 249;											//Conta de 0 a 249(250pulsos) -> T= 250/250k = 1ms 1 interrupção
	TIMSK0=(1<<OCIE0A);										//Habilita interrupção de comparação do canal A do Timer0 -> ISR
}

void CLOCK_incHour(){							//Ajuste hora
	uint8_t tSreg = SREG;						//Guarda estado da CPU (incluso bit que indica se as interrupções globais estão habilitadas)
	cli();										//Desabilitado temporariamente interrupções globais
	gClockHours++;								
	if(gClockHours >= 24) {
		gClockHours = 0;
	}
	gClockSeconds = 0;							//Zera sec e millisec -> conta a partir do inicio daquele min
	gMilliseconds = 0;
	SREG = tSreg;								//Restaura o estado anterior do registrador de status
}

void CLOCK_incMin() {
	uint8_t tSreg = SREG;
	cli();
	gClockMinutes++;
	if(gClockMinutes >= 60) {
		gClockMinutes = 0;
	}
	gClockSeconds = 0;
	gMilliseconds = 0;
	SREG = tSreg;
}


uint8_t CLOCK_getHours() {						//Consulta relogio -> mostra H e min armazenados
	return gClockHours;
}

uint8_t CLOCK_getMinutes() {
	return gClockMinutes;
}

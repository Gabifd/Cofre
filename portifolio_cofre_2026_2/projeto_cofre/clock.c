/*
 * clock.c
 *
 * Created: 12/12/2026 15:43:33
 *  Author: Gabrieli
 */ 

#include <xc.h>
#include <avr/interrupt.h>
#include "clock.h"

volatile uint16_t gMilliseconds=0;
volatile uint8_t gClockSeconds=0;
volatile uint8_t gClockMinutes=0;
volatile uint8_t gClockHours=0;


ISR(TIMER0_COMPA_vect){
	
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
	TCCR0A=(1<<WGM01)|(0<<WGM00);
	TCCR0B=(0<<WGM02)|(0<<CS02)|(1<<CS01)|(1<<CS00);
	OCR0A = 249;
	TIMSK0=(1<<OCIE0A);
}

void CLOCK_incHour(){
	uint8_t tSreg = SREG;
	cli();
	gClockHours++;
	if(gClockHours >= 24) {
		gClockHours = 0;
	}
	gClockSeconds = 0;
	gMilliseconds = 0;
	SREG = tSreg;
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


uint8_t CLOCK_getHours() {
	return gClockHours;
}

uint8_t CLOCK_getMinutes() {
	return gClockMinutes;
}

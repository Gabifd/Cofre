/*
 * clock.h
 *
 * Created: 12/12/2026 15:31:20
 *  Author: Gabrieli
 */ 

//Declaração funções para alterar relógio

#ifndef CLOCK_H_										//If not defined: evitar que seja incluido varias vezes na compilação
#define CLOCK_H_										//Identificação do arquivo para "chamamento"

#include <stdint.h>

void CLOCK_config();									//config TIMER0
uint8_t CLOCK_getHours();								//Retorna hora atual
uint8_t CLOCK_getMinutes();
void CLOCK_incHour();									//Incrementa uma hora
void CLOCK_incMin();

#endif 
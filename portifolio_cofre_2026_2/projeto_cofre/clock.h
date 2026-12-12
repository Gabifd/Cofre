/*
 * clock.h
 *
 * Created: 12/12/2026 15:31:20
 *  Author: Gabrieli
 */ 

#ifndef CLOCK_H_
#define CLOCK_H_

#include <stdint.h>

void CLOCK_config();
uint8_t CLOCK_getHours();
uint8_t CLOCK_getMinutes();
void CLOCK_incHour();
void CLOCK_incMin();

#endif 
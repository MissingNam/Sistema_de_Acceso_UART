/*
 * GccLibrary2.c
 *
 * Created: 4/3/2026 12:43:21
 * Author : jhare
 */ 

#include <avr/io.h>
#include <util/delay.h>
#include "KeyBoardPoll.h"

void Keypad_init(void)
{
	DDRB  |=  0x0F;   // PB0–PB3 salidas
	PORTB |=  0x0F;   // filas en HIGH
	DDRD  &= ~0xF0;   // PD4–PD7 entradas
	PORTD |=  0xF0;   // pull-ups en columnas
}

// Si esto ,muestra cosas raras es porque se me hace que lo conecte mal en arduino
// asi que lo reemapee porque no quize pensar en ello, si falla
// se puede reemapear, ya que los pines B4 a B0 son columnas
// D7 a D4 son las filas
// Repito, SI FALLA O MUESTRA COSAS RARAS REEMAPEALO PARA PROTEUS, NO ESTA MAL CONECTADO
char PressedKey(void)
{
	char key = 0;

	// Fila 0 (PB0 = LOW)
	PORTB = (PORTB & 0xF0) | 0b1110;
	_delay_ms(5);
	if(!(PIND & (1<<7))) key = '*';
	if(!(PIND & (1<<6))) key = '0';
	if(!(PIND & (1<<5))) key = '#';
	if(!(PIND & (1<<4))) key = 'D';
	if(key) { PORTB |= 0x0F; return key; }

	// Fila 1 (PB1 = LOW)
	PORTB = (PORTB & 0xF0) | 0b1101;
	_delay_ms(5);
	if(!(PIND & (1<<7))) key = '7';
	if(!(PIND & (1<<6))) key = '8';
	if(!(PIND & (1<<5))) key = '9';
	if(!(PIND & (1<<4))) key = 'C';
	if(key) { PORTB |= 0x0F; return key; }

	// Fila 2 (PB2 = LOW)
	PORTB = (PORTB & 0xF0) | 0b1011;
	_delay_ms(5);
	if(!(PIND & (1<<7))) key = '4';
	if(!(PIND & (1<<6))) key = '5';
	if(!(PIND & (1<<5))) key = '6';
	if(!(PIND & (1<<4))) key = 'B';
	if(key) { PORTB |= 0x0F; return key; }

	// Fila 3 (PB3 = LOW)
	PORTB = (PORTB & 0xF0) | 0b0111;
	_delay_ms(5);
	if(!(PIND & (1<<7))) key = '1';
	if(!(PIND & (1<<6))) key = '2';
	if(!(PIND & (1<<5))) key = '3';
	if(!(PIND & (1<<4))) key = 'A';

	PORTB |= 0x0F;
	return key;
}
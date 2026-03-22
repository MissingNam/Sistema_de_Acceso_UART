/*
 * Terminal_de_Acceso_UART.c
 *
 * Created: 21/3/2026 10:15:49
 * Author : jhare
 */ 

#include <avr/io.h>
#include <stdbool.h>
#include <stdlib.h>
#include <util/delay.h>
#include <avr/interrupt.h>
#include <stdio.h>
#include "LCD_Lib/LCD.h"
#include "KeyBoard_lin/KeyBoardPoll.h"
#include "PinCOntrol/PinControl.h"

#include "EEPROM_UART/EEPROM.h"
#include "EEPROM_UART/UART.h"

bool pressFlag = false;
char pressedKey = 0;
bool RxFlag = false;


uint8_t current_number = 0;
int numericKey = 0;
uint8_t i = 0;

char tiempo[16];
char clave[4] = {0};
char rxBuffer[10];

// variables para el tiempo
int anio = 2002;
uint8_t mes = 10;
uint8_t dia = 5;

uint8_t hora = 13;
uint8_t minuto = 30;
volatile uint8_t tick = 0;
uint8_t lastTick = 0;


void setupPins();
void executeAction(char pressedKey);


int main(void)
{
	UART_init(BAUD_A, 8, DISABLED, MONOBIT, DISABLED, ENABLED);
	setupPins();
	_delay_ms(100);
	lcd_init();
	Timer1_init();
	

	while (1)
	{
		pressedKey = PressedKey();
		if(pressedKey != 0){
			PORTB &= ~(1<<5);
			PORTD &= ~(1<<2);
			executeAction(pressedKey);
			// Esperar a que se suelte la tecla
			while(PressedKey() != 0);
			_delay_ms(50);  // anti-rebote al soltar
		}
		
		writeTime();
		
		if(RxFlag)
		{
			lcd_goto_xy(0,0);
			UARTAction();
			RxFlag = false;
		}
		
	}
}

void setupPins()
{
	DDRB |= (1<<4);
	PORTB &= ~(1<<4);
	_delay_ms(20);
	PORTB |= (1<<4);
	_delay_ms(20);

	Keypad_init();
	DDRB |= (1<<5);
	DDRD |= (1<<2);
	
}

void executeAction(char pressedKey)
{
	if(pressedKey != '#' && pressedKey != '*' && pressedKey != 'A'&& pressedKey != 'B'&& pressedKey != 'C'&& pressedKey != 'D')
	{
		if(current_number < 3)
		{
			if(current_number == 0)
			{
				lcd_clear();
			}
			lcd_goto_xy(0,current_number);
			_delay_ms(20);
			lcd_write_character(pressedKey);
			
			clave[current_number] = pressedKey;
			
			current_number++;
		}
		
	} else if(pressedKey == '#')
	{
		numericKey = atoi(clave);
		current_number = 0;
		checkEEPROM(numericKey);
		clave[0] = 0;
		clave[1] = 0;
		clave[2] = 0;
		
	}
	
	
	pressedKey = 0;
}

void Timer1_init(void)
{
	TCCR1A = 0;
	TCCR1B = 0;
	
	TCNT1  = 0;                // Contador en 0
	OCR1A  = 15624;            // (16MHz / (1024 * 1Hz)) - 1
	TCCR1B |= (1<<WGM12);     // Modo CTC
	TCCR1B |= (1<<CS12)|(1<<CS10); // Prescaler 1024
	TIMSK1 |= (1<<OCIE1A);    // Habilitar interrupcion
	sei();
}

ISR(TIMER1_COMPA_vect){
	// Esto se ejecuta cada 1 segundo
	tick ++;
	
	if(tick % 5 == 0)
	{
		PORTB &= ~(1<<5);
		PORTD &= ~(1<<2);
	}
}


ISR(USART_RX_vect)
{
	char c = UDR0;

	if(c == '\n' || c == '\r')
	{
		rxBuffer[i] = '\0';
		i = 0;
		RxFlag = true;
	}
	else if(i < sizeof(rxBuffer)-1)
	{
		rxBuffer[i++] = c;
		} else {
		i = 0;
	}
}

void checkEEPROM(int llave)
{
	unsigned char val = EEPROM_read(llave);
	if(val == 0xFF)
	{
		lcd_goto_xy(0,4);
		_delay_ms(20);
		lcd_write_word("Inexistente");
		PORTB |= (1<<5);
		
		// Crear Logger
		
		char logBuffer[50];
		snprintf(logBuffer, sizeof(logBuffer),
		"%02d/%02d/%02d-%02d:%02d:%02d | %03d | Inexistente \n\r",
		dia, mes, anio%100, hora, minuto, tick, llave);
		UART_string(logBuffer);
		
		
	} else {
		switch(val)
		{
			case 0x01:
				lcd_goto_xy(0,4);
				_delay_ms(20);
				lcd_write_word("Acceso");
				PORTD |= (1<<2);
				loggerCreator('A',llave);
				break;
			case 0x02:
				if(hora >= 6 && hora <= 20)
				{
					lcd_goto_xy(0,4);
					_delay_ms(20);
					lcd_write_word("Acceso");
					PORTD |= (1<<2);
					loggerCreator('A',llave);
				} else {
					lcd_goto_xy(0,4);
					_delay_ms(20);
					lcd_write_word("Restringido");
					PORTB |= (1<<5);
					loggerCreator('R',llave);
				} 
				break;
			case 0x03:
			if(hora >= 9 && hora <= 12)
			{
				lcd_goto_xy(0,4);
				_delay_ms(20);
				lcd_write_word("Acceso");
				PORTD |= (1<<2);
				loggerCreator('A',llave);
				} else {
				lcd_goto_xy(0,4);
				_delay_ms(20);
				lcd_write_word("Restringido");
				PORTB |= (1<<5);
				loggerCreator('R',llave);
			}
			break;
		}
		
	}
	
}


void loggerCreator(char tipo, int clave)
{
	if(tipo == 'A')
	{
		char logBuffer[50];
		snprintf(logBuffer, sizeof(logBuffer),
		"%02d/%02d/%02d-%02d:%02d:%02d | %03d | Acceso\n\r",
		dia, mes, anio%100, hora, minuto, tick, clave);
		UART_string(logBuffer);
	} else {
		char logBuffer[50];
		snprintf(logBuffer, sizeof(logBuffer),
		"%02d/%02d/%02d-%02d:%02d:%02d | %03d | Restringido\n\r",
		dia, mes, anio%100, hora, minuto, tick, clave);
		UART_string(logBuffer);
	}
	
}

void timePasses()
{
	if(tick == lastTick) return;  
	lastTick = tick;
	
	if(tick >= 60)
	{
		tick = 0;
		lastTick = 0;
		minuto++;
	}
	if(minuto >= 60)
	{
		minuto = 0;
		hora ++;
	}
	if(hora >= 24)
	{
		hora = 0;
		dia ++;
	}
	
	if(mes == 4 || mes == 6 || mes ==9 || mes == 11)
	{
		if(dia > 30)
		{
			dia = 1;
			mes ++;
		}
	} else if (mes == 2)
	{
		if(dia > 28)
		{
			dia = 1;
			mes ++;
		}
	} else {
		if(dia > 31)
		{
			dia = 1;
			mes ++;
		}
	}
	
	if(mes > 12)
	{
		anio ++;
		mes = 1;
	}
}

void writeTime(){
	timePasses();
	
	lcd_goto_xy(1,0);
	uint8_t anioCorto = anio%100;
	snprintf(tiempo, sizeof(tiempo), "%02d/%02d/%02d-%02d:%02d", dia, mes, anioCorto, hora, minuto);
	
	lcd_write_word(tiempo);
	_delay_ms(10);
	lcd_goto_xy(0,0);
}

void UARTAction()
{
	char keyStart = rxBuffer[0];
	
	if(keyStart == '/'){
		char newID[3];
		newID[0] = rxBuffer[1];
		newID[1] = rxBuffer[2];
		newID[2] = rxBuffer[3];
		
		int idCreation = atoi(newID);
		
		if(rxBuffer[4] == ':')
		{
			uint8_t acces = rxBuffer[5] - '0';
			cli();
			EEPROM_update(idCreation,acces);
			sei();
			UART_string("Id Creada con exito \n\r");
		} else {
			UART_string("Comando Invalido \n\r");
		}
	} else if(keyStart == '*')
	{
		char newID[3];
		newID[0] = rxBuffer[1];
		newID[1] = rxBuffer[2];
		newID[2] = rxBuffer[3];
		
		int idCreation = atoi(newID);
		cli();
		EEPROM_update(idCreation,0xFF);
		sei();
		UART_string("Id Eliminada con exito \n\r");
	} else {
		UART_string("Comando Invalido \n\r");
	}
	
}





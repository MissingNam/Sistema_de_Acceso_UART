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

// Banderas
bool pressFlag = false;
char pressedKey = 0;
bool RxFlag = false;

// Variables globales
uint8_t current_number = 0;
int numericKey = 0;
uint8_t i = 0;

// Arrays para palabras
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
	// Setups iniciales
	UART_init(BAUD_A, 8, DISABLED, MONOBIT, DISABLED, ENABLED);
	setupPins();
	_delay_ms(100);
	lcd_init();
	Timer1_init();
	

	while (1)
	{
		// Me canse de ser bueno, vamos a hacer polling
		pressedKey = PressedKey();
		if(pressedKey != 0){
			PORTB &= ~(1<<5);
			PORTD &= ~(1<<2);
			executeAction(pressedKey);
			// Esperar a que se suelte la tecla
			while(PressedKey() != 0);
			_delay_ms(50);  // anti-rebote al soltar
		}
		
		// Actualizar el display de tiempo
		writeTime();
		
		// Esto se hace cuando llega algo del serial
		if(RxFlag)
		{
			lcd_goto_xy(0,0);
			UARTAction();
			RxFlag = false;
		}
		
	}
}

// Habilitar pin12 para poner alli la pantalla
// init de los pnes del keypad e inializar los pines de los led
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

// Esto es cuando se presiona un boton del teclado
void executeAction(char pressedKey)
{
	// Solo aceptamos numeros
	if(pressedKey != '#' && pressedKey != '*' && pressedKey != 'A'&& pressedKey != 'B'&& pressedKey != 'C'&& pressedKey != 'D')
	{
		// Si hay menos de 3 aun se puede escribir, si no, no
		if(current_number < 3)
		{
			if(current_number == 0)
			{
				lcd_clear();
			}
			lcd_goto_xy(0,current_number);
			_delay_ms(20);
			lcd_write_character(pressedKey);
			// Se guardan en clave para mas tarde
			clave[current_number] = pressedKey;
			current_number++;
		}
		
	} else if(pressedKey == '#')
	{
		// # es el enter, crea el numero y se lo manda a EEPROM para que revise que hay
		// luego reinicia el arreglo de clave
		numericKey = atoi(clave);
		current_number = 0;
		checkEEPROM(numericKey);
		clave[0] = 0;
		clave[1] = 0;
		clave[2] = 0;
		
	}
	
	
	pressedKey = 0;
}

// Esto lo saque de internet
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

// El de tiempo, solo tickea y apaga los leds si estaba encendidos
// cada 5 segundos
ISR(TIMER1_COMPA_vect){
	// Esto se ejecuta cada 1 segundo
	tick ++;
	
	if(tick % 5 == 0)
	{
		PORTB &= ~(1<<5);
		PORTD &= ~(1<<2);
	}
}

// Esto se queda aqui hasta que se llega a un \n o \r en UART
// Se guarda en rxBuffer para mas tarde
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

// Esto revisa las claves
void checkEEPROM(int llave)
{
	// Obtenemos la clave
	unsigned char val = EEPROM_read(llave);
	// Si es 0xFF es que no se ha escrito en esa ubicacion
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
		// Este switch es un poco inecesario pero cuando me di cuenta
		// ya estaba acometido
		switch(val)
		{
			// El tipo 1 siempre tiene acceso
			case 0x01:
				lcd_goto_xy(0,4);
				_delay_ms(20);
				lcd_write_word("Acceso");
				PORTD |= (1<<2);
				loggerCreator('A',llave);
				break;
			case 0x02:
			// El tipo 2 solo entre 6 y 8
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
			// El tipo 3 solo entre 9 y 12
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

// esto revisa si fue un 'A' acceso o 'R' rechazo, y la clave de quien lo intento
// para formar un logger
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

// Esto va pasando el tiempo para actualizarse todo
// segundo, minuto, hora, dia, mes y año, en ese orden
// si es el maximo, lo regresa a 0 (o 1) y incrementa el siguiente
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

// Imprimir eb la segunda linea la fecha y hora
// Formato: DD/MM/YY-HH:mm; porque segundos no cabian
void writeTime(){
	timePasses();
	
	lcd_goto_xy(1,0);
	uint8_t anioCorto = anio%100;
	snprintf(tiempo, sizeof(tiempo), "%02d/%02d/%02d-%02d:%02d", dia, mes, anioCorto, hora, minuto);
	
	lcd_write_word(tiempo);
	_delay_ms(10);
	lcd_goto_xy(0,0);
}

// Este revisa que llego del serial, tiene 2 modos
// primero revisa que es el primer caracter, si no es '/' o '*', dice que es invalido
// EL formato debe ser /xxx:x para creacion y *xxx para eliminacion
void UARTAction()
{
	char keyStart = rxBuffer[0];
	
	if(keyStart == '/'){
		// Extrae los siguientes tres caracteres
		char newID[3];
		newID[0] = rxBuffer[1];
		newID[1] = rxBuffer[2];
		newID[2] = rxBuffer[3];
		
		// Forma el numero con ellos, por esto un 6 debe ser 006.
		int idCreation = atoi(newID);
		
		// Si el siguiente caracter no es ':', el comando es invalidado
		if(rxBuffer[4] == ':')
		{
			// le resta '0' para pasarlo de char a numero (Revisar el ASCII si no me creen) 
			uint8_t acces = rxBuffer[5] - '0';
			// Recuerden desactivar y activar interrupciones al escribir en EEPROM
			cli();
			EEPROM_update(idCreation,acces);
			sei();
			UART_string("Id Creada con exito \n\r");
		} else {
			UART_string("Comando Invalido \n\r");
		}
	} else if(keyStart == '*')
	{
		// si es * solo toma los siguientes 3 caracteres y poner 0xFF en la EEPROM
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





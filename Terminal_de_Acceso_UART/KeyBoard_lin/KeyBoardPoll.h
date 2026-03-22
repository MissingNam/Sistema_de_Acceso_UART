#ifndef KEYBOARD_H_
#define KEYBOARD_H_

#include<avr/io.h>
#include<util/delay.h>

char PressedKey(void);
void Keypad_init(void);


#endif /* KEYBOARD_H_ */
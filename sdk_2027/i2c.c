#include <avr/io.h>
#include <util/delay.h>
#include "i2c.h"

void init_i2c(void){
	TWSR = 0x00; // Prescaler = 1
	TWBR = 72;   // SCL = 16 MHz / (16 + 2*72*1) = 100 kHz
	TWCR = (1<<TWEN);
}

void start(void){
	uint16_t timeout = 10000;
	TWCR = (1<<TWINT)|(1<<TWSTA)|(1<<TWEN);
	while(((TWCR & (1<<TWINT)) == 0) && (--timeout));
}

void write_i2c(uint8_t data){
	uint16_t timeout = 10000;
	TWDR = data;
	TWCR = (1<<TWINT)|(1<<TWEN)|(1<<TWEA);
	while(((TWCR & (1<<TWINT)) == 0) && (--timeout));
}

uint8_t read_i2c(void){
	uint16_t timeout = 10000;
	TWCR = (1<<TWINT)|(1<<TWEN);
	while(((TWCR & (1<<TWINT)) == 0) && (--timeout));
	return TWDR;
}

void stop(void){
	TWCR = (1<<TWINT)|(1<<TWEN)|(1<<TWSTO);
	_delay_ms(1);
}

uint8_t read_i2c_ack(void){
    uint16_t timeout = 10000;
    TWCR = (1<<TWINT)|(1<<TWEN)|(1<<TWEA); // Habilita el envío de ACK
    while(((TWCR & (1<<TWINT)) == 0) && (--timeout));
    return TWDR;
}
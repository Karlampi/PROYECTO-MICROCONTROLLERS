#ifndef USART_H_
#define USART_H_

extern volatile uint8_t cmd_leer_sensor;

void init_usart(unsigned int baudrate);
unsigned char usart_receive( void );
void usart_transmit( uint8_t data );
void usart_transmit_string( char s[] );

#endif /* USART_H_ */
#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/delay.h>
#include "ext_int.h"
#include "usart.h"

void init_ext_int(void) {
    EICRA |= (1 << ISC01);  // Flanco de bajada en INT0 (PD2)
    EICRA &= ~(1 << ISC00);
    EIMSK |= (1 << INT0);   // Habilita interrupción externa INT0
}

ISR(INT0_vect) {
    _delay_ms(30); // Antirrebote básico
    if ((PIND & (1 << PD2)) == 0) {
        cmd_leer_sensor = 1;
    }
}
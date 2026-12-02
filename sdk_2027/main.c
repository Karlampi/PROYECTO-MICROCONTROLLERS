#include <avr/interrupt.h>
#include <avr/io.h>
#include <util/delay.h>
#include <stdio.h>

#include "ports.h"
#include "ext_int.h"
#include "usart.h"
#include "i2c.h"
#include "bme280.h"

int main(void) {
    char trama[36];
    int32_t adc_T, adc_P, adc_H, temp;
    uint32_t pres, hum;

    init_ports();
    init_ext_int();
    init_i2c();
    init_usart(207);
    bme280_init();
    sei();

    while (1) {
        if (cmd_leer_sensor) {
            cmd_leer_sensor = 0;

            bme280_read_data(&adc_T, &adc_P, &adc_H);
            bme280_compensate(adc_T, adc_P, adc_H, &temp, &pres, &hum);

            snprintf(trama, sizeof(trama), "%ld.%02ld,%lu.%02lu,%lu.%02lu\r\n",
                     temp / 100, temp % 100,
                     hum / 100, hum % 100,
                     pres / 100, pres % 100);

            usart_transmit_string(trama);
        }
    }
}
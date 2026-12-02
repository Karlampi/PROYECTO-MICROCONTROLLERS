#include <avr/interrupt.h>
#include <avr/io.h>
#include <util/delay.h>
#include <stdio.h>

#include "ports.h"
#include "usart.h"
#include "i2c.h"
#include "bme280.h"

extern volatile uint8_t cmd_leer_sensor;

int main(void) {
    char t_str[8], p_str[10], h_str[8];
    int32_t adc_T, adc_P, adc_H, temp;
    uint32_t pres, hum;

    init_ports();
    init_i2c();
    init_usart(207);
    bme280_init();
    sei();

    usart_transmit_string("\r\n--- BME280 Listo (T, P, H) ---\r\n");

    while (1) {
        if (cmd_leer_sensor) {
            cmd_leer_sensor = 0;

            bme280_read_data(&adc_T, &adc_P, &adc_H);
            bme280_compensate(adc_T, adc_P, adc_H, &temp, &pres, &hum);

            snprintf(t_str, sizeof(t_str), "%ld.%02ld", temp / 100, temp % 100);
            snprintf(p_str, sizeof(p_str), "%lu.%02lu", pres / 100, pres % 100);
            snprintf(h_str, sizeof(h_str), "%lu.%02lu", hum / 100, hum % 100);

            usart_transmit_string("\r\nT: ");
            usart_transmit_string(t_str);
            usart_transmit_string(" C | P: ");
            usart_transmit_string(p_str);
            usart_transmit_string(" hPa | H: ");
            usart_transmit_string(h_str);
            usart_transmit_string(" %\r\n");
        }
    }
}
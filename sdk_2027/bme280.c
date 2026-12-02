#include <avr/io.h>
#include <util/delay.h>
#include "i2c.h"
#include "bme280.h"

bme280_calib_t calib;
int32_t t_fine;

void bme280_read_bytes(uint8_t reg, uint8_t *buffer, uint8_t longitud) {
    start();
    write_i2c((BME280_ADDR << 1) | 0);
    write_i2c(reg);
    start();
    write_i2c((BME280_ADDR << 1) | 1);
    for (uint8_t i = 0; i < longitud - 1; i++) {
        buffer[i] = read_i2c_ack();
    }
    buffer[longitud - 1] = read_i2c();
    stop();
}

void bme280_init(void) {
    uint8_t buf[24];
    uint8_t buf_h[7];

    // 1. Coeficientes de Temperatura y Presión (0x88 - 0x9F)
    bme280_read_bytes(BME280_REG_CALIB_1, buf, 24);
    calib.dig_T1 = (buf[1] << 8) | buf[0];
    calib.dig_T2 = (buf[3] << 8) | buf[2];
    calib.dig_T3 = (buf[5] << 8) | buf[4];
    calib.dig_P1 = (buf[7] << 8) | buf[6];
    calib.dig_P2 = (buf[9] << 8) | buf[8];
    calib.dig_P3 = (buf[11] << 8) | buf[10];
    calib.dig_P4 = (buf[13] << 8) | buf[12];
    calib.dig_P5 = (buf[15] << 8) | buf[14];
    calib.dig_P6 = (buf[17] << 8) | buf[16];
    calib.dig_P7 = (buf[19] << 8) | buf[18];
    calib.dig_P8 = (buf[21] << 8) | buf[20];
    calib.dig_P9 = (buf[23] << 8) | buf[22];

    // 2. Coeficientes de Humedad (0xA1 y 0xE1 - 0xE7)
    bme280_read_bytes(BME280_REG_CALIB_H1, &calib.dig_H1, 1);
    bme280_read_bytes(BME280_REG_CALIB_2, buf_h, 7);
    calib.dig_H2 = (int16_t)((buf_h[1] << 8) | buf_h[0]);
    calib.dig_H3 = buf_h[2];
    calib.dig_H4 = (int16_t)(((int8_t)buf_h[3] << 4) | (buf_h[4] & 0x0F));
    calib.dig_H5 = (int16_t)(((int8_t)buf_h[5] << 4) | (buf_h[4] >> 4));
    calib.dig_H6 = (int8_t)buf_h[6];

    // 3. Habilitar oversampling x1 en Humedad (DEBE ir antes de 0xF4)
    start();
    write_i2c((BME280_ADDR << 1) | 0);
    write_i2c(BME280_REG_CTRL_HUM);
    write_i2c(0x01); // Oversampling x1 para humedad
    stop();

    // 4. Habilitar Temp, Presión y modo Normal
    start();
    write_i2c((BME280_ADDR << 1) | 0);
    write_i2c(BME280_REG_CONTROL);
    write_i2c(0x27); // Oversampling x1 temp/pres, modo Normal
    stop();
}

void bme280_read_data(int32_t *temp, int32_t *pres, int32_t *hum) {
    uint8_t data[8];
    bme280_read_bytes(BME280_REG_DATA, data, 8);

    *pres = ((int32_t)data[0] << 12) | ((int32_t)data[1] << 4) | (data[2] >> 4);
    *temp = ((int32_t)data[3] << 12) | ((int32_t)data[4] << 4) | (data[5] >> 4);
    *hum  = ((int32_t)data[6] << 8)  | (int32_t)data[7];
}

void bme280_compensate(int32_t adc_T, int32_t adc_P, int32_t adc_H, int32_t *comp_T, uint32_t *comp_P, uint32_t *comp_H) {
    // 1. Temperatura (centésimas de °C: 2485 -> 24.85 °C)
    int32_t var1_T = ((((adc_T >> 3) - ((int32_t)calib.dig_T1 << 1))) * ((int32_t)calib.dig_T2)) >> 11;
    int32_t var2_T = (((((adc_T >> 4) - ((int32_t)calib.dig_T1)) * ((adc_T >> 4) - ((int32_t)calib.dig_T1))) >> 12) * ((int32_t)calib.dig_T3)) >> 14;
    t_fine = var1_T + var2_T;
    *comp_T = (t_fine * 5 + 128) >> 8;

    // 2. Presión (Pascales: 77500 -> 775.00 hPa)
    int32_t var1_P, var2_P;
    uint32_t p;
    var1_P = (((int32_t)t_fine) >> 1) - (int32_t)64000;
    var2_P = (((var1_P >> 2) * (var1_P >> 2)) >> 11) * ((int32_t)calib.dig_P6);
    var2_P = var2_P + ((var1_P * ((int32_t)calib.dig_P5)) << 1);
    var2_P = (var2_P >> 2) + (((int32_t)calib.dig_P4) << 16);
    var1_P = (((calib.dig_P3 * (((var1_P >> 2) * (var1_P >> 2)) >> 13)) >> 3) + ((((int32_t)calib.dig_P2) * var1_P) >> 1)) >> 18;
    var1_P = ((((32768 + var1_P)) * ((int32_t)calib.dig_P1)) >> 15);

    if (var1_P == 0) {
        *comp_P = 0;
    } else {
        p = (((uint32_t)(((int32_t)1048576) - adc_P) - (var2_P >> 12))) * 3125;
        if (p < 0x80000000) {
            p = (p << 1) / ((uint32_t)var1_P);
        } else {
            p = (p / (uint32_t)var1_P) * 2;
        }
        var1_P = (((int32_t)calib.dig_P9) * ((int32_t)(((p >> 3) * (p >> 3)) >> 13))) >> 12;
        var2_P = (((int32_t)(p >> 2)) * ((int32_t)calib.dig_P8)) >> 13;
        *comp_P = (uint32_t)((int32_t)p + ((var1_P + var2_P + calib.dig_P7) >> 7));
    }

    // 3. Humedad Relativa (centésimas de %HR: 4850 -> 48.50 %)
    int32_t v_x1_u32r = (t_fine - ((int32_t)76800));
    v_x1_u32r = (((((adc_H << 14) - (((int32_t)calib.dig_H4) << 20) - (((int32_t)calib.dig_H5) * v_x1_u32r)) + ((int32_t)16384)) >> 15) * (((((((v_x1_u32r * ((int32_t)calib.dig_H6)) >> 10) * (((v_x1_u32r * ((int32_t)calib.dig_H3)) >> 11) + ((int32_t)32768))) >> 10) + ((int32_t)2097152)) * ((int32_t)calib.dig_H2) + 8192) >> 14));
    v_x1_u32r = (v_x1_u32r - (((((v_x1_u32r >> 15) * (v_x1_u32r >> 15)) >> 7) * ((int32_t)calib.dig_H1)) >> 4));
    v_x1_u32r = (v_x1_u32r < 0 ? 0 : v_x1_u32r);
    v_x1_u32r = (v_x1_u32r > 419430400 ? 419430400 : v_x1_u32r);
    uint32_t h_q22_10 = (uint32_t)(v_x1_u32r >> 12);
    *comp_H = (h_q22_10 * 100) >> 10;
}
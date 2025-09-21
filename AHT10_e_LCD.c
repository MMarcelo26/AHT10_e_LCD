#include <stdio.h>
#include <string.h>
#include "pico/stdlib.h"

#include "hardware/i2c.h"
#include "lib/aht10.h"
#include "lib/ssd1306.h"

// --- Configuração do Sensor AHT10 (I2C0) ---
#define I2C_PORT0   i2c0
#define I2C_SDA0    0  // Pino GP0
#define I2C_SCL0    1  // Pino GP1
#define SENSOR_ADDR 0x38

// --- Configuração do Display OLED (I2C1) ---
#define I2C_PORT1   i2c1
#define I2C_SDA1    14 // Pino GP14
#define I2C_SCL1    15 // Pino GP15

// --- Protótipos das funções de interface do AHT10 ---
int i2c_write_sensor(uint8_t addr, const uint8_t *data, uint16_t len);
int i2c_read_sensor(uint8_t addr, uint8_t *data, uint16_t len);
void delay_ms(uint32_t ms);

int main() {
    // Inicializa stdio para debug via USB
    stdio_init_all();

    // --- Inicialização do I2C para o Sensor (I2C0) ---
    i2c_init(I2C_PORT0, 100 * 1000); // 100 kHz
    gpio_set_function(I2C_SDA0, GPIO_FUNC_I2C);
    gpio_set_function(I2C_SCL0, GPIO_FUNC_I2C);
    gpio_pull_up(I2C_SDA0);
    gpio_pull_up(I2C_SCL0);

    // --- Inicialização do I2C para o Display (I2C1) ---
    i2c_init(I2C_PORT1, 400 * 1000); // 400 kHz
    gpio_set_function(I2C_SDA1, GPIO_FUNC_I2C);
    gpio_set_function(I2C_SCL1, GPIO_FUNC_I2C);
    gpio_pull_up(I2C_SDA1);
    gpio_pull_up(I2C_SCL1);

    // --- Configuração do Display OLED ---
    ssd1306_t disp;
    disp.external_vcc = false;
    ssd1306_init(&disp, 128, 64, 0x3C, I2C_PORT1);
    ssd1306_clear(&disp);
    
    // --- Configuração do Sensor AHT10 ---
    AHT10_Handle aht10 = {
        .iface = {
            .i2c_write = i2c_write_sensor,
            .i2c_read = i2c_read_sensor,
            .delay_ms = delay_ms
        }
    };
    
    // Inicializa o AHT10
    if (!AHT10_Init(&aht10)) {
        // Mostra erro no display se falhar
        ssd1306_draw_string(&disp, 0, 20, 1, "Erro no");
        ssd1306_draw_string(&disp, 0, 30, 1, "sensor AHT10!");
        ssd1306_show(&disp);
        while (1); // Trava a execução
    }

    while (true) {
        float temp, hum;
        char temp_str[20];
        char hum_str[20];

        ssd1306_clear(&disp); // Limpa o buffer do display

        if (AHT10_ReadTemperatureHumidity(&aht10, &temp, &hum)) {
            // Formata os dados para exibir no display
            snprintf(temp_str, sizeof(temp_str), "Temp: %.1f C", temp);
            snprintf(hum_str, sizeof(hum_str), "Umid: %.1f %%", hum);

            // Desenha os dados no buffer
            ssd1306_draw_string(&disp, 0, 5, 2, "Monitor");
            ssd1306_draw_string(&disp, 0, 25, 1, temp_str);
            ssd1306_draw_string(&disp, 0, 37, 1, hum_str);

            // --- Lógica de Alerta ---
            if (hum > 70.0) {
                ssd1306_draw_string(&disp, 0, 52, 1, "ALERTA UMIDADE!");
            } else if (temp < 20.0) {
                ssd1306_draw_string(&disp, 0, 52, 1, "ALERTA TEMP. BAIXA!");
            } else {
                ssd1306_draw_string(&disp, 35, 52, 1, "Normal");
            }

        } else {
            ssd1306_draw_string(&disp, 0, 25, 1, "Falha na leitura");
        }

        // Mostra o buffer no display
        ssd1306_show(&disp);

        sleep_ms(2000);
    }
}

// --- Funções de Interface I2C para o AHT10 (usando I2C0) ---

int i2c_write_sensor(uint8_t addr, const uint8_t *data, uint16_t len) {
    int result = i2c_write_blocking(I2C_PORT0, SENSOR_ADDR, data, len, false);
    return result < 0 ? -1 : 0;
}

int i2c_read_sensor(uint8_t addr, uint8_t *data, uint16_t len) {
    int result = i2c_read_blocking(I2C_PORT0, SENSOR_ADDR, data, len, false);
    return result < 0 ? -1 : 0;
}

void delay_ms(uint32_t ms) {
    sleep_ms(ms);
}
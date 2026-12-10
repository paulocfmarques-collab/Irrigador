#pragma once

#include <Arduino.h>

namespace Config
{
// Pinos
constexpr uint8_t PIN_SENSOR_SOLO = A0;

constexpr uint8_t PIN_RELE_BOMBA = D7; // GPIO13; reservado para o futuro relé
constexpr uint8_t PIN_LED_STATUS = LED_BUILTIN;
constexpr uint8_t PIN_BOTAO_PAGINA = D3; // GPIO0; botão FLASH ativo em LOW
constexpr uint8_t PIN_SENSOR_NIVEL_AGUA = D2; // GPIO4; saída PNP adaptada para 3,3 V
constexpr uint8_t NIVEL_AGUA_PRESENTE = HIGH;
constexpr uint8_t PIN_BUZZER = D1; // GPIO5; buzzer passivo via transistor

// OLED SSD1306 128x64
constexpr uint8_t OLED_ADDRESS = 0x3C;

constexpr uint16_t OLED_WIDTH = 128;
constexpr uint16_t OLED_HEIGHT = 64;

// OLED HW-364A
constexpr uint8_t OLED_SDA = 14; // D5
constexpr uint8_t OLED_SCL = 12; // D6

// Calibração inicial
constexpr int SENSOR_SECO = 850;
constexpr int SENSOR_MOLHADO = 350;

// Limites
constexpr int LIMITE_MUITO_SECO = 30;
constexpr int LIMITE_SECO = 50;
constexpr int LIMITE_IDEAL = 75;

// Sistema
constexpr uint32_t TEMPO_LEITURA_MS = 1000;
constexpr uint32_t DEBOUNCE_BOTAO_MS = 50;
constexpr uint32_t TEMPO_BEEP_MS = 180;
constexpr uint32_t INTERVALO_BEEP_MS = 5000;
constexpr unsigned int FREQUENCIA_BUZZER_HZ = 2500;
constexpr uint32_t SERIAL_BAUDRATE = 115200;

// Textos
constexpr char TITULO[] = "Irrigador";

constexpr char MUITO_SECO[] = "MUITO SECO";
constexpr char SECO[] = "SECO";
constexpr char IDEAL[] = "IDEAL";
constexpr char UMIDO[] = "UMIDO";
} // namespace Config

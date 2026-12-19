#pragma once

#include <Arduino.h>

namespace Config
{
// Pinos
constexpr uint8_t PIN_SENSOR_SOLO = A0;

constexpr uint8_t PIN_RELE_BOMBA = D7; // GPIO13; módulo configurado para disparo H
constexpr uint8_t RELE_BOMBA_LIGADO = HIGH;
constexpr uint8_t RELE_BOMBA_DESLIGADO = LOW;
constexpr uint8_t PIN_LED_STATUS = LED_BUILTIN;
constexpr uint8_t PIN_BOTAO_PAGINA = D3;      // GPIO0; botão FLASH ativo em LOW
constexpr uint8_t PIN_SENSOR_NIVEL_AGUA = D2; // GPIO4; saída PNP adaptada para 3,3 V
constexpr uint8_t NIVEL_AGUA_PRESENTE = HIGH;
constexpr uint8_t PIN_BUZZER = D1; // GPIO5; buzzer passivo via transistor

// Conectividade e portal local. Altere a senha antes de compartilhar o firmware.
constexpr char NOME_DISPOSITIVO[] = "Irrigador";
constexpr char NOME_PORTAL[] = "Irrigador_CONFIG";
constexpr char SENHA_PORTAL[] = "Irriga2026"; // WPA2: minimo de 8 caracteres
constexpr uint16_t PORTA_COMANDOS_UDP = 4210;
constexpr int FUSO_HORARIO_PADRAO = -3; // Brasilia

// OLED SSD1306 128x64
constexpr uint8_t OLED_ADDRESS = 0x3C;

constexpr uint16_t OLED_WIDTH = 128;
constexpr uint16_t OLED_HEIGHT = 64;

// OLED HW-364A
constexpr uint8_t OLED_SDA = 14; // D5
constexpr uint8_t OLED_SCL = 12; // D6

// Calibração inicial
constexpr int SENSOR_SECO = 783;    // ADC medido com o solo seco (0% de umidade)
constexpr int SENSOR_MOLHADO = 323; // ADC medido com o solo molhado (100% de umidade)

// Limites
constexpr int LIMITE_MUITO_SECO = 25;
constexpr int LIMITE_SECO = 40;
constexpr int LIMITE_IDEAL_INICIO = 45;
constexpr int LIMITE_IDEAL = 70;
constexpr int LIMITE_ENCHARCADO = 80;
constexpr int UMIDADE_BOMBA_LIGA = LIMITE_SECO;
constexpr int UMIDADE_BOMBA_DESLIGA = LIMITE_IDEAL;

// Sistema
constexpr uint32_t TEMPO_LEITURA_MS = 1000;
constexpr uint32_t DEBOUNCE_BOTAO_MS = 50;
constexpr uint32_t TEMPO_TELA_LIGADA_MS = 30000;
constexpr uint32_t TEMPO_BEEP_MS = 180;
constexpr uint32_t INTERVALO_BEEP_MS = 5000;
constexpr unsigned int FREQUENCIA_BUZZER_HZ = 2500;
constexpr uint32_t TEMPO_BEEP_SEM_AGUA_MS = 500;
constexpr uint32_t INTERVALO_BEEP_SEM_AGUA_MS = 2000;
constexpr unsigned int FREQUENCIA_BUZZER_SEM_AGUA_HZ = 1000;
constexpr uint32_t DURACAO_PULSO_BOMBA_MS = 5000;
constexpr uint32_t TEMPO_ABSORCAO_BOMBA_MS = 30000;
// Limite conservador para evitar irrigação indefinida se o sensor de solo falhar.
constexpr uint8_t MAX_PULSOS_BOMBA_POR_CICLO = 12;
constexpr uint32_t SERIAL_BAUDRATE = 115200;

// Textos
constexpr char TITULO[] = "Irrigador";

constexpr char MUITO_SECO[] = "CRITICO";
constexpr char SECO[] = "SECO";
constexpr char ABAIXO_IDEAL[] = "ABAIXO IDEAL";
constexpr char IDEAL[] = "IDEAL";
constexpr char UMIDO[] = "UMIDO";
constexpr char ENCHARCADO[] = "ENCHARCADO";
} // namespace Config

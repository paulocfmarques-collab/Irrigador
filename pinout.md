# Pinout — Irrigador ESP8266 HW-364A

Este documento descreve as ligações usadas pelo firmware atual e distingue os sinais ativos das expansões planejadas.

## Hardware

- ESP8266 HW-364A com OLED integrado de 0,96 polegada.
- Sensor capacitivo de umidade do solo com saída analógica.
- Display SSD1306 128 × 64, endereço I²C `0x3C`.

## OLED integrado

| Sinal | GPIO | Identificação na placa | Uso |
|---|---:|---|---|
| SDA | GPIO14 | D5 | I²C do OLED (`Wire.begin(14, 12)`) |
| SCL | GPIO12 | D6 | I²C do OLED (`Wire.begin(14, 12)`) |
| Endereço | — | — | `0x3C` |

O display está integrado à placa e usa D5 e D6 conforme a configuração atual do projeto.

## Sensor de umidade

### Ligação usada

| Sensor | ESP8266 |
|---|---|
| `VCC` | `3V3` |
| `GND` | `GND` |
| `AO` | `A0` |

A saída analógica é a utilizada para calcular o percentual. Confira a faixa de tensão compatível com a entrada `A0` da sua placa antes de conectar o sensor.

### Saída digital alternativa

| Sensor | ESP8266 |
|---|---|
| `DO` | GPIO digital escolhido |

A saída digital informa apenas o estado do comparador do módulo. O firmware atual não lê `DO`.

## Conflito conhecido: pino do relé

`config.h` define atualmente `PIN_RELE_BOMBA = D5`, mas D5 (`GPIO14`) já é usado como SDA do OLED. O firmware atual ainda não configura nem aciona o relé. **Não conecte o relé a D5 enquanto o OLED estiver ligado.**

Antes de implementar o acionamento da bomba:

1. Escolha um GPIO que esteja livre e seja adequado durante a inicialização do ESP8266.
2. Atualize `PIN_RELE_BOMBA` em `config.h` e este documento.
3. Verifique o comportamento de boot da placa e do módulo de relé.
4. Use estágio de acionamento e alimentação apropriados; não ligue a bomba diretamente ao GPIO.

D7 (`GPIO13`) aparece como possibilidade de expansão, mas não está configurado nem validado para essa função neste firmware.

## Mapa de uso atual

| Pino | GPIO | Estado no projeto |
|---|---:|---|
| A0 | Entrada ADC | Sensor capacitivo, saída `AO` |
| D5 | GPIO14 | SDA do OLED; também definido incorretamente como pino de relé futuro |
| D6 | GPIO12 | SCL do OLED |
| D7 | GPIO13 | Sem uso pelo firmware; possibilidade futura sujeita a validação |

Não trate os demais pinos como automaticamente livres: confirme o esquema da placa HW-364A e os requisitos de inicialização do ESP8266 antes de conectar novos periféricos.

## Calibração

Os parâmetros `SENSOR_SECO` e `SENSOR_MOLHADO`, atualmente `850` e `350`, estão em `config.h`. Faça medições com o sensor real e atualize esses valores para a montagem e o substrato utilizados. Consulte o [README principal](README.md#calibração-do-sensor).

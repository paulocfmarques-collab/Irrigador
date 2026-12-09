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

## Relé da bomba (reservado)

`config.h` reserva `PIN_RELE_BOMBA = D7` (`GPIO13`). D7 não conflita com o OLED, que usa D5 e D6 nesta configuração. O firmware ainda não configura nem aciona o relé; essa definição apenas reserva o pino para uma implementação futura.

Antes de implementar o acionamento da bomba:

1. Verifique se D7 está exposto e livre na revisão da sua placa.
2. Configure o GPIO para manter o relé desligado durante a inicialização e confirme a polaridade do módulo.
3. Use estágio de acionamento e alimentação apropriados; não ligue a bobina do relé ou a bomba diretamente ao GPIO.

## Botão FLASH — troca de página

O botão FLASH integrado é lido em `D3` (`GPIO0`) com `INPUT_PULLUP`; pressionado, o sinal fica em nível baixo. Um toque curto alterna entre a página de umidade e a página de diagnóstico do sensor. A leitura usa debounce de 50 ms.

GPIO0 também participa da seleção do modo de boot. Não mantenha FLASH pressionado ao ligar ou reiniciar a placa; isso pode iniciar o modo de gravação em vez do firmware.

## Mapa de uso atual

| Pino | GPIO | Estado no projeto |
|---|---:|---|
| A0 | Entrada ADC | Sensor capacitivo, saída `AO` |
| D5 | GPIO14 | SDA do OLED |
| D6 | GPIO12 | SCL do OLED |
| D7 | GPIO13 | Reservado em `config.h` para o futuro relé; ainda não acionado pelo firmware |
| D3 | GPIO0 | Botão FLASH integrado; troca de página, respeitando a restrição de boot |

Não trate os demais pinos como automaticamente livres: confirme o esquema da placa HW-364A e os requisitos de inicialização do ESP8266 antes de conectar novos periféricos.

## Calibração

Os parâmetros `SENSOR_SECO` e `SENSOR_MOLHADO`, atualmente `850` e `350`, estão em `config.h`. Faça medições com o sensor real e atualize esses valores para a montagem e o substrato utilizados. Consulte o [README principal](README.md#calibração-do-sensor).

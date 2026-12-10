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

## Sensor de nível do reservatório — XKC-Y25-PNP

O XKC-Y25-PNP é instalado **do lado de fora** de um reservatório não metálico. Posicione-o na altura mínima segura para a bomba: com água presente nesse ponto, a saída deve indicar que há água disponível. A detecção depende do material e da espessura da parede; faça o teste no próprio reservatório antes de confiar no sinal.

| Fio do sensor | Ligação |
|---|---|
| Marrom `VCC` | 5 V regulados |
| Azul `GND` | GND da alimentação e GND comum com o ESP8266 |
| Amarelo `OUT` | Divisor resistivo descrito abaixo; nó do divisor vai a `D2` / `GPIO4` |
| Preto `M` | Deixar desconectado e isolado para saída normalmente aberta |

### Adaptação da saída PNP

A saída do sensor pode atingir a tensão usada para alimentá-lo. Alimente-o em **5 V** e não leve `OUT` diretamente ao GPIO, que trabalha em 3,3 V.

```text
Sensor OUT (amarelo) ── 10 kΩ ──┬── D2 / GPIO4
                                └── 20 kΩ ── GND
Sensor GND (azul) ──────────────────────── GND do ESP8266
```

Com 5 V na saída, o divisor entrega aproximadamente 3,33 V ao GPIO. O resistor de 20 kΩ também mantém a entrada em LOW quando a saída PNP está desligada. Esse nível fica abaixo do máximo de 3,6 V especificado para a entrada do ESP8266, mas próximo dele: use uma alimentação regulada de 5 V e não alimente o sensor em 12 V com esse divisor.

Com o fio preto `M` isolado, a configuração normalmente aberta deve produzir saída ativa quando o sensor detecta líquido. O firmware interpreta `HIGH` como água presente e `LOW` como sem água. A serial mostra o estado e o nível bruto de D2 (`HIGH (1)` ou `LOW (0)`) a cada leitura periódica; confira essa polaridade com o LED do sensor.

> **Limite atual do firmware:** o estado do sensor aparece no OLED e na serial. O relé da bomba ainda não é controlado pelo código, então a bomba não será desligada automaticamente até a lógica do atuador ser implementada.

## Relé da bomba (reservado)

`config.h` reserva `PIN_RELE_BOMBA = D7` (`GPIO13`). D7 não conflita com o OLED, que usa D5 e D6 nesta configuração. O firmware ainda não configura nem aciona o relé; essa definição apenas reserva o pino para uma implementação futura.

Antes de implementar o acionamento da bomba:

1. Verifique se D7 está exposto e livre na revisão da sua placa.
2. Configure o GPIO para manter o relé desligado durante a inicialização e confirme a polaridade do módulo.
3. Use estágio de acionamento e alimentação apropriados; não ligue a bobina do relé ou a bomba diretamente ao GPIO.

## Botão FLASH — troca de página

O botão FLASH integrado é lido em `D3` (`GPIO0`) com `INPUT_PULLUP`; pressionado, o sinal fica em nível baixo. Um toque curto alterna entre a página de umidade e a página de diagnóstico do sensor. A leitura usa debounce de 50 ms.

GPIO0 também participa da seleção do modo de boot. Não mantenha FLASH pressionado ao ligar ou reiniciar a placa; isso pode iniciar o modo de gravação em vez do firmware.

## Buzzer de aviso de solo seco

O firmware usa um **buzzer piezo passivo** ligado ao pino `D1` (`GPIO5`). Ele recebe um tom de 2,5 kHz por 180 ms, repetido a cada 5 s, enquanto a leitura de umidade estiver abaixo de `LIMITE_SECO` (50%) e a tela principal estiver ativa. Ao sair para a tela de diagnóstico, o buzzer é silenciado; ao retornar à tela principal, o aviso recomeça se o solo continuar seco.

Não alimente o buzzer pelo GPIO. Use um transistor NPN como chave: `D1` ao resistor de base (por exemplo, 1 kΩ), emissor ao GND e coletor ao terminal negativo do buzzer; ligue o terminal positivo do buzzer à alimentação compatível com o componente. Um resistor de 10 kΩ entre base e GND mantém o transistor desligado durante a inicialização. Una o GND da alimentação ao GND do ESP8266. Para buzzer magnético/indutivo, adicione um diodo de flyback em paralelo, com cátodo no positivo.

O firmware gera o tom com `tone()` e interrompe a saída com `noTone()` quando o solo deixa de estar seco. Confirme a polaridade indicada no buzzer e a tensão nominal impressa ou informada pelo fabricante antes de ligar a alimentação.

## Mapa de uso atual

| Pino | GPIO | Estado no projeto |
|---|---:|---|
| A0 | Entrada ADC | Sensor capacitivo, saída `AO` |
| D5 | GPIO14 | SDA do OLED |
| D6 | GPIO12 | SCL do OLED |
| D7 | GPIO13 | Reservado em `config.h` para o futuro relé; ainda não acionado pelo firmware |
| D3 | GPIO0 | Botão FLASH integrado; troca de página, respeitando a restrição de boot |
| D2 | GPIO4 | Saída do sensor de nível após divisor resistivo |
| D1 | GPIO5 | Sinal de 2,5 kHz para buzzer passivo via transistor |

Não trate os demais pinos como automaticamente livres: confirme o esquema da placa HW-364A e os requisitos de inicialização do ESP8266 antes de conectar novos periféricos.

## Calibração

Os parâmetros `SENSOR_SECO` e `SENSOR_MOLHADO`, atualmente `850` e `350`, estão em `config.h`. Faça medições com o sensor real e atualize esses valores para a montagem e o substrato utilizados. Consulte o [README principal](README.md#calibração-do-sensor).

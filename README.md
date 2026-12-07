<div align="center">

# Irrigador Inteligente

### Monitoramento de umidade do solo com ESP8266 e display OLED

Firmware Arduino para ler um sensor capacitivo, estimar a umidade do solo e apresentar o resultado localmente.

![Plataforma](https://img.shields.io/badge/plataforma-ESP8266-239120?logo=espressif&logoColor=white)
![Linguagem](https://img.shields.io/badge/linguagem-C%2B%2B-00599C?logo=cplusplus&logoColor=white)
![Estado](https://img.shields.io/badge/estado-monitoramento-informational)

</div>

---

## Visão geral

O **Irrigador Inteligente** usa uma placa ESP8266 HW-364A com display OLED integrado de 0,96 polegada. Um sensor capacitivo conectado à entrada analógica fornece a leitura usada para calcular um percentual relativo de umidade.

O firmware classifica esse percentual em quatro estados e apresenta os dados no OLED e no monitor serial. A implementação atual é de **monitoramento**: o controle de uma bomba está previsto, mas ainda não faz parte do firmware.

## O que ele faz

- Lê o sensor capacitivo pela entrada `A0`.
- Converte a leitura ADC em um percentual calibrável entre 0% e 100%.
- Classifica o resultado como muito seco, seco, ideal ou úmido.
- Exibe percentual e estado em um OLED SSD1306 128 × 64.
- Envia leitura ADC e percentual pela serial a 115200 baud.
- Mantém pinos, limites e parâmetros em um único arquivo de configuração.

## Componentes

| Componente | Uso no projeto |
|---|---|
| ESP8266 HW-364A OLED | Processamento, ADC e display integrado |
| Sensor capacitivo de umidade | Leitura analógica em `A0` |
| OLED SSD1306 128 × 64 | Interface local por I²C, endereço `0x3C` |

Para conexões completas, consulte [`pinout.md`](pinout.md).

## Arquitetura

```mermaid
flowchart LR
    sensor[SensorSolo] -->|ADC e percentual| core[Irrigador]
    core -->|estado e percentual| oled[DisplayOLED]
    core -->|leitura e percentual| serial[Monitor serial]
```

| Módulo | Responsabilidade |
|---|---|
| `SensorSolo` | Lê `A0` e converte ADC em percentual com os pontos de calibração. |
| `Irrigador` | Classifica o percentual usando os limites de `config.h`. |
| `DisplayOLED` | Inicializa o OLED e atualiza as informações visuais. |
| `Irrigador.ino` | Inicializa os módulos e executa o ciclo periódico. |

## Começar

### Requisitos

- Arduino IDE com suporte a placas ESP8266.
- Placa ESP8266 HW-364A ou configuração compatível.
- Bibliotecas **Adafruit SSD1306** e **Adafruit GFX Library**.
- Sensor capacitivo ligado a `3V3`, `GND` e `A0`.

### Compilar e carregar

1. Clone ou baixe este repositório.
2. Abra `Irrigador.ino` na Arduino IDE.
3. Instale as duas bibliotecas pelo gerenciador de bibliotecas.
4. Selecione uma placa ESP8266 compatível e a porta correta.
5. Confira a calibração em `config.h`, compile e carregue.
6. Abra o monitor serial em 115200 baud para acompanhar as leituras.

O projeto usa ainda `Wire` e funções do core Arduino para ESP8266, como `analogRead`, `map` e `constrain`.

## Calibrar o sensor

Em [`config.h`](config.h), os pontos iniciais são `SENSOR_SECO = 850` e `SENSOR_MOLHADO = 350`. Calibre com o sensor e o solo que serão usados:

1. Anote a leitura de `analogRead(A0)` na condição seca escolhida.
2. Anote a leitura na condição úmida escolhida, sem submergir a eletrônica.
3. Atualize `Config::SENSOR_SECO` e `Config::SENSOR_MOLHADO`.
4. Verifique o resultado em diferentes condições de umidade e ajuste se necessário.

A leitura seca corresponde a 0% e a úmida a 100%. O resultado é uma estimativa relativa, dependente do sensor, da instalação e do substrato.

## Estados indicados

| Percentual | Estado |
|---:|---|
| 0–29% | Muito seco |
| 30–49% | Seco |
| 50–74% | Ideal |
| 75–100% | Úmido |

Os pontos de corte são configuráveis em `config.h`.

## Pinagem resumida

| Sinal | ESP8266 |
|---|---|
| Sensor `AO` | `A0` |
| Sensor `VCC` | `3V3` |
| Sensor `GND` | `GND` |
| OLED `SDA` | `D5` / `GPIO14` |
| OLED `SCL` | `D6` / `GPIO12` |

**Atenção:** `PIN_RELE_BOMBA` ainda está definido como `D5` em `config.h`, o mesmo pino usado pelo SDA do OLED. O relé não é acionado no firmware atual. Escolha um pino separado e atualize a configuração e [`pinout.md`](pinout.md) antes de desenvolver o controle da bomba.

## Estrutura

```text
├── Irrigador.ino
├── config.h
├── SensorSolo.h / SensorSolo.cpp
├── Irrigador.h / Irrigador.cpp
├── DisplayOLED.h / DisplayOLED.cpp
├── README.md
├── README_GITHUB.md
├── pinout.md
└── changelog.md
```

## Roadmap

- [ ] Definir um GPIO livre para o futuro relé.
- [ ] Implementar controle seguro de bomba com histerese.
- [ ] Avaliar interface web e MQTT.
- [ ] Registrar histórico de medições.
- [ ] Documentar ensaios e resultados de calibração em hardware.

## Documentação do projeto

- [`README.md`](README.md): guia principal e estado atual.
- [`pinout.md`](pinout.md): ligações, GPIOs e conflito conhecido.
- [`changelog.md`](changelog.md): histórico de alterações.

---

Projeto experimental para monitoramento local de umidade do solo com ESP8266.

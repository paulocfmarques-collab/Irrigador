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
- Monitora a presença de água no reservatório com um sensor capacitivo XKC-Y25-PNP.
- Emite bipes periódicos quando a umidade do solo fica abaixo de 50% na escala calibrada.
- Exibe percentual e estado em um OLED SSD1306 128 × 64.
- Alterna entre a tela de umidade e a tela de diagnóstico com um toque curto no botão FLASH.
- Envia leitura ADC, percentual, estado do reservatório e nível lógico bruto de D2 pela serial a 115200 baud.
- Mantém pinos, limites e parâmetros em um único arquivo de configuração.

## Componentes

| Componente | Uso no projeto |
|---|---|
| ESP8266 HW-364A OLED | Processamento, ADC e display integrado |
| Sensor capacitivo de umidade | Leitura analógica em `A0` |
| OLED SSD1306 128 × 64 | Interface local por I²C, endereço `0x3C` |
| Buzzer piezo passivo | Tom intermitente quando o solo está seco; acionado por transistor |

Para conexões completas, consulte [`pinout.md`](pinout.md).

## Arquitetura

```mermaid
flowchart LR
    sensor[SensorSolo] -->|ADC e percentual| core[Irrigador]
    nivel[SensorNivelAgua] -->|água disponível| core
    core -->|estado e percentual| oled[DisplayOLED]
    core -->|leitura e percentual| serial[Monitor serial]
    core -->|solo abaixo do limite| buzzer[Buzzer passivo]
```

| Módulo | Responsabilidade |
|---|---|
| `SensorSolo` | Lê `A0` e converte ADC em percentual com os pontos de calibração. |
| `SensorNivelAgua` | Lê a saída do XKC-Y25-PNP e indica se há água no nível do sensor. |
| `Irrigador` | Classifica o percentual usando os limites de `config.h`. |
| `DisplayOLED` | Inicializa o OLED e atualiza as informações visuais. |
| `Irrigador.ino` | Inicializa os módulos, executa o ciclo periódico e controla o aviso sonoro. |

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
| Sensor de nível `OUT` (após divisor) | `D2` / `GPIO4` |
| Buzzer passivo (com transistor) | `D1` / `GPIO5` |
| Relé da bomba (reservado) | `D7` / `GPIO13` |

`PIN_RELE_BOMBA` está reservado em `D7` (`GPIO13`), livre dos pinos usados pelo OLED. O firmware ainda não configura nem aciona o relé. Use um estágio de acionamento adequado e defina o estado desligado durante a inicialização antes de implementar o controle da bomba.

O sensor XKC-Y25-PNP deve ser alimentado em **5 V regulados**. A saída PNP pode chegar à tensão de alimentação, portanto não conecte `OUT` diretamente ao ESP8266. Use divisor de 10 kΩ em série entre `OUT` e `D2`, e 20 kΩ entre `D2` e GND; com 5 V, o sinal fica em aproximadamente 3,33 V. Una o GND do sensor ao GND do ESP8266. Deixe o fio preto `M` isolado para a configuração normalmente aberta: saída alta quando detecta água. O sensor usa `LOW` como ausência de água. Não alimente o sensor em 12 V com esse divisor.

O firmware exibe e registra o estado do nível. Como o controle do relé ainda não existe, essa leitura **ainda não desliga uma bomba automaticamente**.

O buzzer piezo passivo em D1/GPIO5 recebe um tom de 2,5 kHz por 180 ms, repetido a cada 5 s, enquanto a umidade estiver abaixo de `LIMITE_SECO` (50%) e a tela principal estiver ativa. Ao alternar para a tela de diagnóstico, o buzzer é silenciado; ao voltar à tela principal, o aviso recomeça se o solo continuar seco. O buzzer deve ser acionado por transistor, conforme o esquema em [`pinout.md`](pinout.md).

O botão FLASH (`D3`/`GPIO0`) alterna entre duas páginas: umidade e estado do solo; leitura ADC e parâmetros de calibração. O botão é ativo em nível baixo e tem debounce de 50 ms. Evite mantê-lo pressionado ao ligar ou reiniciar a placa, pois GPIO0 também seleciona o modo de inicialização do ESP8266.

## Estrutura

```text
├── Irrigador.ino
├── config.h
├── SensorSolo.h / SensorSolo.cpp
├── SensorNivelAgua.h / SensorNivelAgua.cpp
├── Irrigador.h / Irrigador.cpp
├── DisplayOLED.h / DisplayOLED.cpp
├── README.md
├── pinout.md
└── changelog.md
```

## Roadmap

- [ ] Implementar e testar o controle do relé em D7 com estado seguro durante a inicialização.
- [ ] Implementar controle seguro de bomba com histerese.
- [ ] Avaliar interface web e MQTT.
- [ ] Registrar histórico de medições.
- [ ] Documentar ensaios e resultados de calibração em hardware.

## Documentação do projeto

- [`pinout.md`](pinout.md): ligações e GPIO reservado para o relé.
- [`changelog.md`](changelog.md): histórico de alterações.

---

Projeto experimental para monitoramento local de umidade do solo com ESP8266.

# Pinout — Irrigador ESP8266 HW-364A

Este documento descreve as ligações usadas pelo firmware atual e distingue os sinais ativos das expansões planejadas.

## Hardware

- ESP8266 HW-364A com OLED integrado de 0,96 polegada.
- Capacitive Soil Moisture Sensor V2.0.0, saída analógica especificada de 0 a 3 V, alimentação de 3,3 a 5 V.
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
| `VCC` | `3V3` ou `5V` (use a mesma tensão da calibração registrada) |
| `GND` | `GND` |
| `AO` | `A0` |

A sonda nova tem saída analógica especificada de 0 a 3 V. O ESP8266 integrado aceita no pino ADC do chip no máximo 1,0 V; algumas placas acrescentam um divisor na entrada identificada como `A0`, mas a faixa pode variar entre revisões. Confirme a faixa da sua HW-364A antes de ligar `AO`: se `A0` aceitar somente 0 a 1 V, use um divisor externo que limite 3 V a no máximo 1 V (por exemplo, 20 kΩ em série de `AO` a `A0` e 10 kΩ de `A0` a GND). Não conecte a saída de 0 a 3 V diretamente a uma entrada limitada a 1 V.

O firmware lê `A0` com `analogRead()`. Para o sensor V2.0.0 instalado nesta montagem, os pontos registrados em `config.h` são `SENSOR_SECO = 795` e `SENSOR_MOLHADO = 340`. A leitura menor corresponde ao solo mais úmido nesta calibração. Os pontos também dependem da tensão de alimentação usada na medição; se mudar entre 3,3 V e 5 V, recalibre. Recalibre ainda se mudar a sonda, o substrato ou a posição de instalação.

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

O estado do sensor aparece no OLED e na serial, e também é usado como intertravamento do relé: `LOW` (sem água) desliga a bomba.

## Módulo de relé da bomba

O módulo mostrado é de um canal, com relé de bobina **5 VDC**, bornes de contato `NC`, `COM` e `NO`, e seleção de disparo `H/L`. O corpo do relé informa 10 A em 250 VAC e 10 A em 30 VDC; isso é a marcação do componente e não garante que qualquer bomba possa ser chaveada nessa corrente. Confira as inscrições dos bornes na placa antes de ligar, pois a foto não permite confirmar a ordem visual com segurança.

`PIN_RELE_BOMBA = D7` (`GPIO13`). O firmware configura o pino como saída desligada na inicialização. A ligação do lado de controle é:

| Borne/parte do módulo | Ligação proposta |
|---|---|
| `DC+` | Positivo de 5 V da fonte externa de 3 A |
| `DC-` | Negativo/GND da fonte externa, comum ao GND do ESP8266 |
| `IN` | `D7` / `GPIO13` |
| Jumper `H/L` | Posição `H` para disparo em nível alto; validar a posição impressa na placa |

Ligue o positivo da fonte externa regulada de **5 V / 3 A** ao pino `5V` da placa ESP8266 e ao borne `DC+` do módulo. Ligue o negativo da fonte ao `GND` da placa e ao borne `DC-`. Faça essas derivações diretamente nos terminais da fonte; não conduza a corrente da bomba pelas trilhas ou pinos da placa. Um resistor de 10 kΩ entre `IN` e `DC-` pode manter o disparo H inativo durante o reset do ESP.

Em `H`, o sinal alto em `IN` deve energizar o relé. O GPIO do ESP8266 fornece lógica de 3,3 V; confirme que o seu módulo aceita esse nível antes de conectar D7. Não alimente a bobina pelo GPIO nem conecte os 5 V ao pino `3V3`. Evite manter a fonte externa e o USB alimentando simultaneamente o pino de 5 V, a menos que o esquema da revisão da placa confirme isolamento contra retorno de corrente.

Para uma **bomba DC de baixa tensão**, use os contatos normalmente abertos para que ela fique desligada quando o módulo estiver sem energia:

```text
Positivo de 5 V da fonte externa ── COM
NO ── positivo da bomba de 5 V
Negativo da bomba ── negativo da fonte externa
NC ── sem ligação
```

O desenho acima pressupõe uma bomba **de 5 V**. A fonte de 3 A só pode alimentar placa, módulo e bomba se a soma das correntes, incluindo a corrente de partida da bomba, ficar dentro da capacidade da fonte e da fiação. Confira a corrente nominal e de partida da bomba; se ela exigir outra tensão ou exceder a capacidade disponível, use uma fonte adequada para a bomba e mantenha a carga nos contatos do relé. Para bomba de rede (127/220 V), não use este esquema de baixa tensão: a instalação exige proteção e isolamento apropriados e deve ser feita por pessoa qualificada.

**Lógica implementada:** para o lírio-da-paz, quando a umidade cai abaixo de 40% e há água, a bomba liga por 5 s. O relé desliga durante 30 s para a água ser absorvida e a leitura estabilizar; o ciclo se repete até atingir 70%. Cada ciclo permite no máximo 12 pulsos (60 s totais de bomba ligada). Se o limite for atingido sem chegar a 70%, a bomba desliga, o OLED sinaliza falha e o controle fica bloqueado até reiniciar a placa após inspeção. Se faltar água, o relé desliga imediatamente e aguarda a detecção de água para retomar, preservando a contagem de pulsos do ciclo. O firmware classifica menos de 25% como crítico e mais de 80% como encharcado. O firmware usa disparo ativo em nível alto; confirme que a entrada `IN` do seu módulo reconhece 3,3 V e deixe o jumper em `H`. O relé não deve ser conectado a uma bomba de rede usando o esquema de baixa tensão acima.

## Botão FLASH — troca de página

O botão FLASH integrado é lido em `D3` (`GPIO0`) com `INPUT_PULLUP`; pressionado, o sinal fica em nível baixo. Cada toque curto avança entre quatro telas OLED: umidade/irrigação, diagnóstico do sensor, rede/web (Wi-Fi, SSID, IP, RSSI e MQTT) e relógio (hora, data, estado NTP e fuso). O toque acende o display e reinicia o temporizador de 30 segundos. Após 30 segundos sem toque, o OLED apaga; uma nova pressão avança a página e o acende novamente. A leitura usa debounce de 50 ms.

GPIO0 também participa da seleção do modo de boot. Não mantenha FLASH pressionado ao ligar ou reiniciar a placa; isso pode iniciar o modo de gravação em vez do firmware.

## Buzzer de aviso de solo seco

O firmware usa um **buzzer piezo passivo** ligado ao pino `D1` (`GPIO5`). Com a tela principal ativa, o aviso de solo seco é um tom de 2,5 kHz por 180 ms a cada 5 s. Se o reservatório estiver sem água, o tom prioritário muda para 1 kHz por 500 ms a cada 2 s. Ao sair para a tela de diagnóstico, o buzzer é silenciado; ao voltar, o aviso correspondente recomeça.

Não alimente o buzzer pelo GPIO. Use um transistor NPN como chave: `D1` ao resistor de base (por exemplo, 1 kΩ), emissor ao GND e coletor ao terminal negativo do buzzer; ligue o terminal positivo do buzzer à alimentação compatível com o componente. Um resistor de 10 kΩ entre base e GND mantém o transistor desligado durante a inicialização. Una o GND da alimentação ao GND do ESP8266. Para buzzer magnético/indutivo, adicione um diodo de flyback em paralelo, com cátodo no positivo.

O firmware gera os tons com `tone()` e interrompe a saída com `noTone()` quando não há condição de alarme ou quando a tela de diagnóstico está ativa. Confirme a polaridade indicada no buzzer e a tensão nominal impressa ou informada pelo fabricante antes de ligar a alimentação.

## Mapa de uso atual

| Pino | GPIO | Estado no projeto |
|---|---:|---|
| A0 | Entrada ADC | Sensor capacitivo, saída `AO` |
| D5 | GPIO14 | SDA do OLED |
| D6 | GPIO12 | SCL do OLED |
| D7 | GPIO13 | Entrada `IN` do relé, disparo H ativo em nível alto |
| D3 | GPIO0 | Botão FLASH integrado; troca de página, respeitando a restrição de boot |
| D2 | GPIO4 | Saída do sensor de nível após divisor resistivo |
| D1 | GPIO5 | Tons de 2,5 kHz/1 kHz para buzzer passivo via transistor |

Não trate os demais pinos como automaticamente livres: confirme o esquema da placa HW-364A e os requisitos de inicialização do ESP8266 antes de conectar novos periféricos.

## Calibração

Os parâmetros `SENSOR_SECO` e `SENSOR_MOLHADO`, atualmente `795` e `340`, estão em `config.h`. Eles correspondem às leituras informadas para solo seco e molhado nesta sonda e instalação. Consulte o [README principal](README.md#calibração-do-solo).

## Rede e integrações

A conectividade não ocupa GPIOs adicionais. O firmware oferece portal Wi-Fi em `Irrigador_CONFIG` (senha definida por `SENHA_PORTAL` em `config.h`), painel HTTP na porta 80, NTP, comandos UDP na porta 4210 e ArduinoOTA sem senha pela IDE. Prometheus lê `/metrics`; Home Assistant usa MQTT Discovery via broker local. O histórico das dez irrigações fica persistido e é consultável por `HISTORY` via UDP/Serial ou na rota `/historico`. Veja [configuracao_web.md](configuracao_web.md) para rotas, portas e credenciais.

A atualização OTA é pela Arduino IDE, não pelo navegador. A primeira gravação e a recuperação são por USB. MQTT e painel HTTP não usam TLS/autenticação nesta adaptação; mantenha-os em uma rede local confiável.

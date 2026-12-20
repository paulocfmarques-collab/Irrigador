<div align="center">

# Irrigador Inteligente

### Controle automático de irrigação com ESP8266, painel web e integrações locais

Firmware Arduino para a placa ESP8266 HW-364A com OLED integrado, sensor capacitivo de solo, sensor de nível do reservatório, buzzer e bomba acionada por relé.

![ESP8266](https://img.shields.io/badge/MCU-ESP8266-239120?logo=espressif&logoColor=white)
![Arduino](https://img.shields.io/badge/Firmware-Arduino_C%2B%2B-00878F?logo=arduino&logoColor=white)
![Web](https://img.shields.io/badge/Painel-Web-2563eb)
![Home Assistant](https://img.shields.io/badge/Home_Assistant-MQTT-18BCF2?logo=homeassistant&logoColor=white)
![Prometheus](https://img.shields.io/badge/M%C3%A9tricas-Prometheus-E6522C?logo=prometheus&logoColor=white)

</div>

---

## O que o projeto faz

- Mede a umidade relativa do substrato pela entrada ADC `A0`.
- Para o lírio-da-paz, inicia a irrigação abaixo de 40% e para ao atingir 70%; classifica abaixo de 25% como crítico e acima de 80% como encharcado.
- Mantém a bomba ligada por 5 segundos e aguarda 30 segundos para absorção antes de uma nova leitura.
- Interrompe a bomba imediatamente quando o sensor indica falta de água no reservatório.
- Limita o ciclo a 12 pulsos; o limite gera falha no OLED e na serial e bloqueia novo ciclo até reiniciar após inspeção.
- Emite tons diferentes para solo seco e reservatório vazio; o buzzer fica silencioso fora da tela principal.
- O OLED apaga após 30 segundos. O primeiro toque no FLASH acorda a página atual por mais 30 segundos. Com o display ligado, os toques seguintes percorrem as quatro telas e renovam o tempo.
- Mantém no ESP as 10 irrigações concluídas mais recentes, com data, hora e umidade.
- Oferece painel web com estado do solo, reservatório, bomba, rede, relógio e comandos de diagnóstico.
- Configura até cinco redes Wi-Fi, fuso horário e horário de verão pelo navegador.
- Sincroniza o relógio por NTP.
- Atualiza o firmware pela rede usando **ArduinoOTA na Arduino IDE**.
- Publica métricas em `/metrics` para Prometheus.
- Integra sensores do irrigador ao Home Assistant por MQTT Discovery.

## Hardware e pinagem

| Sinal | ESP8266 HW-364A |
|---|---|
| Sensor de solo `AO` | `A0` |
| OLED `SDA` / `SCL` | `D5` / `D6` |
| Botão FLASH | `D3` / `GPIO0` |
| Sensor XKC-Y25-PNP `OUT`, após divisor | `D2` / `GPIO4` |
| Buzzer passivo, via transistor | `D1` / `GPIO5` |
| Entrada `IN` do relé, disparo H | `D7` / `GPIO13` |

O sensor atual é o **Capacitive Soil Moisture Sensor V2.0.0**, com saída analógica especificada de 0–3 V. Os pontos de calibração registrados são ADC 783 para solo 100% seco e ADC 323 para solo 100% molhado. A porcentagem é relativa ao sensor e ao substrato; os pontos 783/323 são válidos para a tensão de alimentação usada quando foram medidos. Se mudar a alimentação entre 3,3 V e 5 V, repita a calibração. Confira a faixa máxima aceita pelo A0 da sua revisão da HW-364A antes de ligar `AO`; o pino ADC do ESP8266 sozinho suporta até 1 V, embora algumas placas tenham divisor integrado. Se a entrada da sua placa for limitada a 1 V, use o divisor descrito em [pinout.md](pinout.md#sensor-de-umidade).

O XKC-Y25-PNP usa alimentação regulada de 5 V. A saída PNP passa pelo divisor resistivo de 10 kΩ em série e 20 kΩ entre D2 e GND. O buzzer não é acionado diretamente pelo GPIO. A placa e o módulo de relé usam a fonte externa de 5 V / 3 A descrita nos esquemas; a corrente de partida da bomba precisa caber na capacidade da fonte, do relé e dos fios.

- [Esquema elétrico em Mermaid](esquema_eletrico.md)
- [Pinout e ligações detalhadas](pinout.md)

## Compilar e carregar

1. Instale o suporte a placas ESP8266 na Arduino IDE e selecione uma placa ESP8266 compatível com a HW-364A.
2. Instale as bibliotecas **Adafruit GFX Library**, **Adafruit SSD1306** e **PubSubClient**.
3. Abra `Irrigador.ino`, confira os parâmetros em `config.h` e compile.
4. Faça a primeira gravação por USB. A atualização pela IDE na rede depende da opção de flash selecionada oferecer espaço para OTA.
5. Abra o Monitor Serial em 115200 baud.

Não compilei nem testei esta adaptação. Compile e valide na sua placa antes de usar o OTA ou conectar a bomba.

## Primeiro acesso e redes Wi-Fi

O ponto de acesso de configuração usa:

| Configuração | Valor inicial |
|---|---|
| SSID | `Irrigador_CONFIG` |
| Senha | `Irriga2026` |
| Endereço | `http://192.168.4.1/` |

Conecte-se ao ponto de acesso e abra `/config`. É possível salvar até cinco redes; a placa tenta as redes na ordem dos campos. A senha em branco preserva a senha salva se o SSID não mudar. Depois de salvar, o ESP8266 reinicia.

Quando conectado ao Wi-Fi, o painel abre em `http://IP_DO_ESP8266/`. A configuração de redes também fica disponível em `/config`. Se a conexão cair, o portal reaparece; as novas tentativas às redes salvas são feitas sem bloquear o ciclo de irrigação.

Altere `NOME_PORTAL` e `SENHA_PORTAL` em `config.h` antes de instalar o dispositivo em uma rede compartilhada.

## Relógio

A página `/config` permite ajustar o fuso inteiro entre UTC−12 e UTC+14, ativar o acréscimo manual de uma hora e solicitar sincronização NTP. O padrão é UTC−3. A hora exige uma rede Wi-Fi com acesso à Internet e libera UDP 123/DNS para os servidores `a.st1.ntp.br`, `pool.ntp.org` e `time.nist.gov`.

## Painel e serviços web

| Página/endpoint | Uso |
|---|---|
| `/` | Painel do irrigador e comandos de diagnóstico |
| `/config` | Redes Wi-Fi, fuso, horário de verão e NTP |
| `/ota` | Instruções de atualização pela porta de rede da Arduino IDE |
| `/homeassistant` | Broker MQTT e configuração do Discovery |
| `/prometheus` | Servidor Prometheus, porta local de métricas, intervalo e configuração para scrape |
| `/metrics` | Métricas Prometheus na porta configurada (80 por padrão) |
| `/prometheus.yml` | Download do exemplo de configuração do Prometheus |
| `/api/status` | Estado atual em JSON |
| `/api/stats` | Estatísticas persistentes em JSON para Grafana |
| `/api/faults` | Histórico circular persistente de falhas e recuperações |
| `/falhas` | Histórico de falhas em tabela legível no navegador |
| `/historico` | Últimas 10 irrigações concluídas |
| `/api/history` | Histórico de irrigações em JSON |
| `/api/command` | Comandos de diagnóstico permitidos pela web |

A porta HTTP não tem autenticação. Use o painel somente em uma rede local confiável e não publique a porta 80 na Internet. O portal de configuração usa WPA2 com a senha definida em `config.h`.

## OTA pela Arduino IDE

A atualização é feita pela **porta de rede da Arduino IDE**, anunciada como `Irrigador` via mDNS/ArduinoOTA, na porta 8266 do protocolo ESP8266, sem senha OTA. Durante o envio, o OLED mostra uma barra e o percentual recebido. Não há upload de firmware pelo navegador. Mantenha o dispositivo em uma rede local confiável, pois outros dispositivos nessa rede podem tentar atualizar o firmware. A senha WPA2 do portal continua configurada por `SENHA_PORTAL`.

A primeira gravação e a recuperação de uma falha devem ser feitas por USB. O OTA só funciona com conexão Wi-Fi e uma configuração de flash com espaço para imagem OTA. Consulte [configuracao_web.md](configuracao_web.md#ota-pela-arduino-ide).

## Prometheus

Em `/prometheus`, configure o endereço do servidor Prometheus, a porta local do endpoint de métricas (80 por padrão) e o intervalo de coleta. A porta do painel web permanece 80; se escolher outra porta para métricas, ela atende somente `/metrics`. A página gera o job YAML e permite baixá-lo em `/prometheus.yml`, no estilo do M5NanoC6.

O Prometheus usa coleta direta (pull): acesse `/metrics` pelo ESP8266. Salvar as preferências no irrigador não altera o arquivo nem configura remotamente o servidor Prometheus. O endpoint publica leituras do solo, estado dos dispositivos e integrações, RSSI, uptime, setpoints e tempos configurados, além das estatísticas persistentes de irrigação.

A rota `/api/stats` fornece JSON para integrar ao Grafana com um datasource compatível com APIs HTTP/JSON. O dashboard Grafana pronto para importar, usando Prometheus, está em [grafana-dashboard-irrigador.json](grafana-dashboard-irrigador.json). O Prometheus precisa alcançar o endereço do ESP8266 na rede local. O intervalo configurado no dispositivo é uma sugestão para o YAML; a frequência real depende também da configuração do servidor Prometheus.

O histórico de falhas fica em uma área circular persistente da EEPROM: mantém os 48 eventos mais recentes e informa quantos antigos foram sobrescritos. Veja `/falhas` no navegador, consulte `/api/faults` em JSON ou envie `FAULTS` pela Serial/UDP. Ele registra resets, falhas de inicialização, reservatório vazio/restaurado, limite de pulsos, falhas e recuperações de rede/MQTT, ADC saturado e erros de OTA/gravação. O Prometheus expõe a contagem total e os tipos ainda presentes no histórico; o Grafana mostra a série recente por tipo. O ESP continua a irrigação se o OLED falhar; o buzzer de alerta continua habilitado.

## Home Assistant

Em `/homeassistant`, informe o host e a porta do broker MQTT (1883 por padrão) e, se necessário, usuário e senha. O dispositivo publica por MQTT Discovery cinco entidades de monitoramento (umidade do solo, ADC, reservatório com estados **Cheio/Vazio**, bomba e falha do ciclo) e um botão para solicitar sincronização NTP.

A integração é de monitoramento: o Home Assistant não aciona a bomba. O MQTT desta implementação não usa TLS; prefira broker e rede local confiáveis. Instale a biblioteca **PubSubClient** pelo Library Manager da Arduino IDE.

## Comandos

Os comandos aceitam maiúsculas ou minúsculas e estão disponíveis pela Serial (115200 baud) e UDP (porta 4210). A página inicial permite executar uma lista restrita de comandos de diagnóstico; ações administrativas ficam disponíveis pela Serial/UDP. `HISTORY` retorna as dez últimas irrigações concluídas. A data e a hora dependem de uma sincronização NTP válida.

| Comando | Função |
|---|---|
| `HELP` | Lista comandos |
| `STATUS` / `INFO` | Estado geral, irrigação e conectividade |
| `STATS` | Estatísticas acumuladas em JSON |
| `RESET_STATS` | Zera estatísticas. Aceito somente por UDP na porta 4210 |
| `SOIL` | ADC e umidade calculada |
| `TANK` | Estado do reservatório |
| `PUMP_STATUS` | Bomba, falha e pulsos usados no ciclo |
| `HISTORY` | Dez últimas irrigações concluídas |
| `FAULTS` | Histórico persistente de falhas e recuperações |
| `IP` / `RSSI` / `NET_INFO` | Diagnóstico da rede |
| `TIME` / `DATE` | Hora e data locais |
| `NTP_SYNC` / `NTP_STATUS` | Sincronização e estado do relógio |
| `SET_FUSO:-3` | Salva fuso inteiro entre −12 e +14 |
| `DST_ON` / `DST_OFF` | Liga ou desliga o acréscimo manual de uma hora |
| `REBOOT` | Reinicia o ESP8266 |
| `RESET_WIFI` | Apaga redes e reinicia no portal |

Detalhes, rotas e formatos estão em [configuracao_web.md](configuracao_web.md).

## Calibração do solo

Em `config.h`, `SENSOR_SECO = 783` e `SENSOR_MOLHADO = 323` são os pontos medidos para esta sonda. O percentual é relativo ao sensor e substrato instalados, não uma medida universal de teor de água. Registre novas leituras se mudar a sonda, o substrato ou sua posição; ajuste também `UMIDADE_BOMBA_LIGA` e `UMIDADE_BOMBA_DESLIGA` conforme a planta. O roteiro está em [validacao_bancada.md](validacao_bancada.md).

### Faixa configurada para o lírio-da-paz

| Leitura relativa | Classificação/ação |
|---|---|
| Abaixo de 25% | Crítico; a bomba já deve estar irrigando |
| 25% a menos de 40% | Seco; iniciar irrigação abaixo de 40% |
| 40% a menos de 45% | Abaixo da faixa ideal; acompanhar. Se o ciclo já começou, continuar até 70% |
| 45% a menos de 70% | Faixa ideal de referência; durante irrigação, continuar os pulsos até 70% |
| 70% a 80% | Úmido; bomba desligada |
| Acima de 80% | Encharcado; não irrigar |

Os limites são pontos de referência do sensor calibrado nessa montagem. Ajuste-os com medições no substrato real da planta.

## Documentação do projeto

- [Configuração web, relógio, redes, comandos, OTA, Prometheus e Home Assistant](configuracao_web.md)
- [Validação e registro de ensaios](validacao_bancada.md)
- [Pinout](pinout.md)
- [Esquema elétrico](esquema_eletrico.md)
- [Histórico de alterações](changelog.md)

---

Projeto experimental de irrigação automática local com ESP8266. O funcionamento da bomba e as proteções permanecem locais; conectividade e integrações complementam o controle, sem substituí-lo.

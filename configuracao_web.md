# Configuração web e integrações

Este guia descreve a adaptação para o ESP8266 HW-364A das funções úteis do projeto M5NanoC6: configuração de redes, relógio/NTP, comandos, ArduinoOTA, métricas Prometheus e Home Assistant. Não foram portados serviços específicos de LCD, clima ou hardware do M5NanoC6.

## Acesso à rede

O portal de configuração inicia como ponto de acesso WPA2:

| Item | Valor inicial |
|---|---|
| SSID | `Irrigador_CONFIG` |
| Senha | `Irriga2026` |
| IP | `192.168.4.1` |
| Página de redes | `/config` |

Altere `NOME_PORTAL` e `SENHA_PORTAL` em `config.h` antes de distribuir o firmware. Essa senha protege o ponto de acesso de configuração; o ArduinoOTA fica sem senha.

Cadastre até cinco redes na página. A senha pode ficar vazia para manter a credencial da mesma posição e SSID. Um SSID vazio remove aquela posição. As redes são tentadas na ordem dos campos; cada tentativa tem tempo limitado e a próxima tentativa de ciclo ocorre após 10 minutos. A conexão e a espera são processadas sem bloquear o ciclo de irrigação. O ponto de acesso aparece quando não há conexão ou durante as tentativas de recuperação; conectado à rede normal, acesse o painel pelo IP obtido no roteador.

As credenciais ficam em EEPROM em formato simples, sem criptografia. O HTTP não tem autenticação; use uma rede confiável e não encaminhe a porta 80 para a Internet.

## Relógio e NTP

A página `/config` permite escolher fuso UTC inteiro entre −12 e +14, habilitar o acréscimo manual de uma hora e solicitar sincronização. O padrão é UTC−3, sem horário de verão. Ao conectar à rede, o ESP8266 consulta `a.st1.ntp.br`, `pool.ntp.org` e `time.nist.gov`; isso exige acesso à Internet, DNS e UDP 123.

O painel apresenta hora, data e estado NTP. O relógio não tem bateria RTC: após desligar, a hora precisa ser sincronizada novamente. Os comandos `TIME`, `DATE`, `NTP_SYNC`, `NTP_STATUS`, `SET_FUSO:-3`, `DST_ON` e `DST_OFF` também ajustam e consultam o relógio.

## Rotas HTTP

| Método | Rota | Ação |
|---|---|---|
| GET | `/` | Painel de umidade, bomba, reservatório, rede, relógio e MQTT |
| GET | `/api/status` | Estado atual em JSON |
| GET | `/historico` | Últimas 10 irrigações concluídas |
| GET | `/api/history` | Histórico em JSON para consulta/integração |
| POST | `/api/command` | Executa comandos de diagnóstico permitidos pela web, incluindo `HISTORY` |
| GET | `/config` | Formulário de redes e relógio |
| POST | `/salvar` | Persiste as redes e reinicia o dispositivo |
| POST | `/set_fuso` | Salva `fuso` e a caixa opcional `dst` |
| POST | `/ntp_sync` | Solicita sincronização NTP |
| GET/POST | `/homeassistant` | Consulta e salva configuração MQTT Discovery |
| GET/POST | `/prometheus` | Configura endereço do servidor Prometheus, porta local de métricas e intervalo |
| GET/POST | `/api/prometheus/config` | Lê ou salva as preferências Prometheus em JSON/formulário |
| GET | `/metrics` | Métricas no formato Prometheus, na porta configurada (80 por padrão) |
| GET | `/prometheus.yml` | Baixa YAML de scrape com o IP atual |
| GET | `/ota` | Instruções de OTA pela Arduino IDE; não recebe firmware |
| POST | `/reboot` | Agenda reinicialização |
| POST | `/reset_wifi` | Apaga redes cadastradas e reinicia |

### Painel

O painel atualiza `/api/status` a cada tres segundos. Ele nao tem botao para ligar a bomba manualmente: o firmware local continua controlando os ciclos, o intertravamento do reservatorio e o limite de pulsos. A interface web aceita comandos de leitura como `STATUS`, `SOIL`, `TANK`, `PUMP_STATUS` e `HISTORY`.

## Comandos Serial e UDP

- **Serial:** 115200 baud, linha terminada em LF ou CRLF, máximo de 255 caracteres ASCII.
- **UDP:** porta 4210; envie um comando como texto e leia a resposta do mesmo endpoint remetente.
- Os comandos não diferenciam maiúsculas/minúsculas.
- As ações administrativas `REBOOT` e `RESET_WIFI` não são aceitas pelo endpoint de comandos HTTP.

| Comando | Resultado |
|---|---|
| `HELP` | Lista os comandos suportados |
| `STATUS`, `INFO` | Rede, relógio, sensores, bomba, MQTT e uptime |
| `SOIL` | Leitura ADC e umidade estimada |
| `TANK` | Estado lógico do sensor do reservatório |
| `PUMP_STATUS` | Estado, quantidade de pulsos e falha travada |
| `HISTORY` | Dez últimas irrigações concluídas, com data, hora e umidade |
| `IP`, `RSSI`, `NET_INFO` | Endereço, sinal e dados da rede |
| `TIME`, `DATE` | Hora e data locais |
| `NTP_SYNC`, `NTP_STATUS` | Solicita e consulta a sincronização |
| `SET_FUSO:<n>` | Salva fuso inteiro de −12 a +14, exemplo `SET_FUSO:-3` |
| `DST_ON`, `DST_OFF` | Liga/desliga o acréscimo manual de uma hora |
| `REBOOT` | Reinicia o dispositivo |
| `RESET_WIFI` | Apaga as redes e reinicia no portal |

Os comandos de leitura também estão acessíveis pela caixa de diagnóstico do painel. A web não executa comandos arbitrários recebidos do navegador.

## OTA pela Arduino IDE

O firmware habilita ArduinoOTA quando conectado ao Wi-Fi. O hostname anunciado é `Irrigador`; selecione a porta de rede em **Ferramentas > Porta** na Arduino IDE e use **Carregar**. O OTA não solicita senha. Durante a transferência, o OLED exibe uma barra de progresso e o percentual recebido; a tela normal e o buzzer ficam suspensos até o fim ou erro da atualização.

A atualização é feita pela IDE, não por formulário HTTP. A opção de flash precisa reservar espaço para OTA. Faça a primeira gravação e mantenha a recuperação por USB. Sem senha OTA, qualquer equipamento com acesso à rede local pode tentar enviar firmware; use uma rede confiável.

## Histórico de irrigações

O ESP8266 mantém em EEPROM as dez irrigações concluídas mais recentes. Um registro é criado quando o ciclo atinge a umidade de desligamento e contém data/hora local (quando NTP foi sincronizado) e a umidade medida. Os registros sobrevivem a reinicializações e são substituídos em ordem circular quando o histórico enche. Consulte `/historico` no navegador, `/api/history` em JSON ou envie `HISTORY` pela Serial/UDP na porta 4210.

## Faixa de umidade para o lírio-da-paz

O padrão do firmware inicia a bomba abaixo de 40% e encerra o ciclo ao atingir 70%. A classificação indica crítico abaixo de 25%, seco de 25% a menos de 40%, abaixo do ideal de 40% a menos de 45%, ideal de 45% a menos de 70%, úmido de 70% a 80% e encharcado acima de 80%. Esses valores são relativos à calibração do sensor e ao substrato; valide a resposta com a planta e a montagem reais.

## Prometheus no estilo M5NanoC6

A página `/prometheus` configura o endereço do servidor Prometheus, a porta do endpoint `/metrics` no ESP8266 e o intervalo (5 a 3600 s). As preferências persistem no ESP8266. A porta 80 permanece com o painel, API e configuração; se a porta de métricas for diferente de 80, ela atende somente `/metrics`. A porta 8266 é reservada ao ArduinoOTA. O endpoint pode ser habilitado ou desabilitado sem alterar a configuração do servidor Prometheus.

O modo é coleta direta (**pull**): Prometheus consulta `http://IP_DO_IRRIGADOR:PORTA/metrics`. A página gera o job YAML e oferece `/prometheus.yml` para download. Salvar no irrigador não edita o servidor Prometheus; o arquivo gerado inclui `scrape_configs`; se o servidor já tiver um arquivo de configuração, copie somente o item `- job_name: irrigador` para a lista existente e recarregue o serviço. O endereço do servidor fica salvo como referência; o target YAML usa o IP do irrigador atual, que convém reservar no roteador.

`GET /api/prometheus/config` retorna `host`, `port`, `interval`, `enabled`, `active_port`, `web_port`, `mode="pull"` e `scrape_config`. `POST /api/prometheus/config` aceita formulário `application/x-www-form-urlencoded` com `host`, `port`, `interval` e, opcionalmente, `enabled`. A porta deve estar entre 1 e 65535, exceto 8266, reservado ao OTA; o intervalo vai de 5 a 3600 s. A nova porta de métricas é aplicada após a resposta, sem mover a interface web da porta 80.

O endpoint publica gauges para:

| Métrica | Significado |
|---|---|
| `irrigador_soil_moisture_percent` | Umidade relativa estimada |
| `irrigador_soil_adc` | Leitura analógica bruta |
| `irrigador_tank_water` | 1 se há água detectada |
| `irrigador_pump_running` | 1 se a bomba está ligada |
| `irrigador_irrigation_fault` | 1 se o limite do ciclo foi atingido |
| `irrigador_pump_pulses` | Pulsos usados no ciclo atual |
| `irrigador_wifi_connected` | 1 se o Wi-Fi está conectado |

Baixe `/prometheus.yml` e use a configuração no servidor. Exemplo:

```yaml
scrape_configs:
  - job_name: irrigador
    scrape_interval: 15s
    metrics_path: /metrics
    static_configs:
      - targets: ['192.168.1.50:80']
```

Substitua o IP e a porta pelos valores atuais do ESP8266. A configuração gerada usa o IP disponível ao fazer o download e a porta salva; se algum deles mudar, atualize o alvo no Prometheus.

## Home Assistant / MQTT Discovery

A página `/homeassistant` configura host do broker, porta (1883 por padrão), usuário e senha opcionais, habilitação e intervalo de publicação (5 a 3600 s). A biblioteca **PubSubClient** é necessária.

As entidades enviadas via MQTT Discovery são:

- sensor numérico de umidade do solo;
- sensor numérico ADC;
- sensor textual do reservatório, com estados `Cheio` e `Vazio`;
- binary sensor de bomba em funcionamento;
- binary sensor de falha do ciclo;
- botão para solicitar sincronização NTP.

O identificador MQTT é `irrigador_<chipId>`. Tópicos principais: `irrigador/<id>/state` e `irrigador/<id>/availability`; configurações Discovery são publicadas em `homeassistant/<componente>/<id>/<entidade>/config`. A integração é de monitoramento; não há comando MQTT para acionar a bomba.

Ao conectar ao broker, o firmware também remove a configuração Discovery antiga do reservatório como binary sensor, para evitar que a entidade anterior continue aparecendo com estado molhado/seco. A conexão MQTT desta adaptação não usa TLS. Mantenha o broker na rede local, use credenciais próprias e não exponha o broker ou painel diretamente à Internet.

## Dependências e limites desta adaptação

- ESP8266 Arduino Core: `ESP8266WiFi`, `ESP8266WebServer`, `DNSServer`, `EEPROM`, `WiFiUdp`, `ArduinoOTA` e `time.h`.
- Bibliotecas Arduino: **PubSubClient**, **Adafruit GFX Library** e **Adafruit SSD1306**.
- O endpoint Prometheus é somente servidor de métricas; não faz conexão de saída para um servidor Prometheus.
- Não foram portados clima, LCD 20×4, Home Assistant controls de LED/IR, métricas de sistema exclusivas do ESP32-C6 ou upload OTA por navegador.
- Relógio, Wi-Fi, MQTT e HTTP dependem da rede; a lógica de irrigação permanece local.

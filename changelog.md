# Changelog

Histórico das alterações do projeto.

## Não lançado

### Firmware e configuração web

- Adaptada a conectividade para ESP8266 HW-364A com portal WPA2 e cadastro persistente de até cinco redes Wi-Fi.
- Adicionados painel responsivo, API `/api/status`, comandos de diagnóstico pela web, Serial 115200 e UDP 4210.
- Adicionado relógio NTP, configuração de fuso UTC e ajuste manual de horário de verão, persistidos em EEPROM.
- Adicionado ArduinoOTA para atualização pela porta de rede da Arduino IDE; não há upload de firmware pelo navegador.
- Removida a senha do ArduinoOTA; a senha WPA2 do portal de configuração permanece independente.
- Adicionada barra de progresso OTA no OLED, com percentual durante o envio pela Arduino IDE.
- Adaptada a configuração Prometheus ao fluxo M5NanoC6: servidor de referência, porta local configurável para `/metrics`, intervalo, API persistente e YAML de coleta direta.
- Adicionado MQTT Discovery para Home Assistant com cinco entidades de monitoramento e um botão para solicitar sincronização NTP.
- As integrações somente monitoram o irrigador; o controle da bomba e o intertravamento continuam locais.
- Adicionadas telas OLED de rede/web e relógio/NTP ao ciclo de páginas do botão FLASH.
- Adicionado desligamento automático do OLED após 30 s; o botão FLASH acende a tela e reinicia o temporizador.
- Ajustado o primeiro toque após o descanso para manter a página atual ao acender o OLED.
- Adicionadas estatísticas persistentes de ciclos, acionamentos e tempo da bomba, falta de água e falhas por limite.
- Adicionado `/api/stats` em JSON para Grafana, métricas Prometheus e dashboard Grafana importável.
- Ampliadas as métricas Prometheus com RSSI, NTP, MQTT, uptime e parâmetros de irrigação; modernizado o dashboard com indicadores e gráficos históricos.
- Adicionado `RESET_STATS`, aceito exclusivamente por UDP na porta 4210.
- Adicionado histórico circular de 48 falhas/eventos em EEPROM, consultável por `/api/faults` e `FAULTS`.
- Adicionada a página `/falhas` com tabela legível, severidade em português e atualização automática; `/api/faults` permanece disponível em JSON.
- Expostas ao Prometheus as contagens totais e recentes por tipo de evento; adicionado gráfico de falhas ao dashboard.
- Registrados resets, falhas e recuperações de reservatório, rede/MQTT, ADC, OTA e persistência; falha do OLED não bloqueia mais o controle da irrigação.
- Adicionado histórico persistente das dez irrigações concluídas, disponível pela web, JSON e comando `HISTORY` via UDP/Serial.
- Ajustadas as faixas para lírio-da-paz: ligar a bomba abaixo de 40%, parar em 70%, crítico abaixo de 25% e encharcado acima de 80%.
- Ajustada a entidade do reservatório no Home Assistant para exibir `Cheio`/`Vazio`, sem classe de umidade; removida a descoberta antiga de estado molhado/seco.
- Identificado o sensor como Capacitive Soil Moisture Sensor V2.0.0 e atualizada a calibração para os valores mais recentes: ADC 783 para seco e 323 para molhado; documentada a faixa de entrada de `A0`.

### Documentação

- README refeito para a placa ESP8266 e as integrações deste projeto.
- Criado `configuracao_web.md` com rotas, redes, relógio, comandos, OTA, Prometheus e Home Assistant.
- Atualizados pinout, esquema Mermaid e roteiro de validação para a conectividade.

### Validação pendente

- Compilar e validar a adaptação pelo usuário na placa ESP8266 HW-364A; nenhum build foi executado nesta alteração.
- Verificar ArduinoOTA pela IDE, scrape Prometheus, MQTT Discovery e reconexão Wi-Fi.
- Confirmar a opção de flash/OTA do ESP8266 e registrar as medições reais da bomba e calibração no roteiro.
## v0.2.0

### Alterado

- Projeto migrado para ESP8266 HW-364A com OLED integrado.
- Display OLED configurado para resolução 128 × 64.
- Barramento I²C configurado com SDA em GPIO14 (D5), SCL em GPIO12 (D6) e endereço `0x3C`.

### Adicionado

- `config.h` para centralizar parâmetros do sistema.
- Classe `SensorSolo` para leitura ADC e cálculo do percentual de umidade.
- Classe `Irrigador` para classificação do estado do solo.
- Classe `DisplayOLED` para apresentação no SSD1306.
- Saída de leitura ADC e percentual pela serial.

### Removido

- Dependência de `analogReadResolution()` e de configurações específicas do ESP32.

### Histórico de validação registrado

- O registro anterior do projeto informa que OLED, ADC, Wi-Fi, flash, RAM e GPIOs foram verificados em hardware. O firmware e os arquivos disponíveis neste repositório não incluem os procedimentos ou resultados detalhados desses ensaios.

### Planejado

- Compilação e validação em bancada dos tempos de pulso/absorção e do intertravamento de água.
- Confirmação da corrente nominal e de partida da bomba em relação à fonte de 5 V / 3 A.
- Integração com Telegram.

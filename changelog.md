# Changelog

Histórico das alterações documentadas para o projeto.

## Não lançado

### Documentação

- README revisado para refletir os módulos, as conexões, a calibração e o comportamento presentes no firmware.
- README atualizado com a pinagem reservada para o futuro relé em D7/GPIO13.
- Pinout revisado para indicar D7 como GPIO reservado para o relé, sem acionamento implementado.
- Botão FLASH em D3/GPIO0 passou a alternar entre a tela de umidade e a tela de diagnóstico do sensor.
- Adicionada leitura do botão com pull-up interno e debounce não bloqueante.
- Ciclo principal passou a atualizar as leituras periodicamente, sem o atraso de um segundo que bloqueava a leitura do botão.
- Registrado que o firmware atual monitora o solo e ainda não controla uma bomba nem oferece conectividade de rede.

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

- Implementação e validação do acionamento do relé em D7, incluindo estado seguro durante a inicialização.
- Classe de acionamento, relé apropriado e lógica de histerese.
- Interface web, Telegram, MQTT e integração com Grafana.

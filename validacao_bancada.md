# Calibração e validação em bancada

Este roteiro registra o que precisa ser conferido antes de deixar o irrigador operar sem supervisão. O firmware está configurado para pulsos de bomba de **5 s**, pausas de **30 s**, início abaixo de **40%**, parada em **70%** e máximo de **12 pulsos por ciclo**.

> **Estado atual (12/12/2026):** o usuário confirmou que o sistema está funcionando. Os resultados numéricos e detalhes dos ensaios ainda não foram informados; registre-os abaixo quando disponíveis. Calibração no vaso e medições elétricas também precisam ser documentadas.

## 1. Preparação e segurança

- Confira todas as ligações pelo [`esquema_eletrico.md`](esquema_eletrico.md) e pelo [mapa de pinos](pinout.md).
- Faça calibração e ensaios iniciais com a bomba desconectada dos contatos do relé.
- Para verificar a comutação, use multímetro em continuidade ou uma carga de teste de baixa tensão e corrente conhecida.
- Não deixe a bomba funcionar a seco. Nos ensaios com bomba, mantenha a entrada e o corpo da bomba nas condições exigidas pelo fabricante.
- Não use simultaneamente USB e a fonte externa no pino `5V`, salvo se a revisão da placa tiver proteção contra retorno de corrente.
- Mantenha qualquer carga de rede elétrica fora deste roteiro e do esquema de baixa tensão.

## 2. Compilação e inspeção inicial

1. Abra `Irrigador.ino` na Arduino IDE, selecione a placa ESP8266 compatível e compile.
2. Carregue o firmware e abra a serial em 115200 baud.
3. Confirme as mensagens de inicialização e as leituras de ADC, umidade, reservatório, D2 e estado da bomba.
4. Com a carga da bomba ainda desconectada, confirme que o relé começa desligado e não fica energizado durante a inicialização.

**Resultado:** ☐ aprovado ☐ reprovado — Observações: ______________________________

## 3. Sensor de nível e intertravamento

1. Com a bomba desconectada, teste o XKC-Y25-PNP no reservatório real, na altura mínima segura para a bomba.
2. Confirme na serial e no OLED que água detectada corresponde a `D2 HIGH` e que ausência de água corresponde a `D2 LOW`.
3. Com ausência de água, confirme que o relé permanece desligado mesmo com o sensor de solo indicando menos de 40%.
4. Recoloque água e confirme que o estado muda. Se a umidade ainda estiver abaixo do alvo, o ciclo pode prosseguir.
5. Desconecte o sensor de nível apenas durante o ensaio com a bomba desconectada; o pull-down deve resultar em `LOW` e manter a saída desligada.

**Resultado:** ☐ aprovado ☐ reprovado — Observações: ______________________________

## 4. Calibração do sensor de solo

O sensor instalado é o **Capacitive Soil Moisture Sensor V2.0.0**. A calibração concluída registrou ADC 783 no solo seco (0% de umidade) e ADC 323 no solo molhado (100% de umidade), com a tensão de alimentação usada nessas medições. Se mudar essa tensão entre 3,3 V e 5 V, faça a calibração novamente. Antes de conectar `AO`, confirme que a entrada `A0` da placa aceita a tensão da sonda; o ADC interno do ESP8266 aceita até 1 V, então use divisor externo se a HW-364A não tiver divisor integrado suficiente. Faça a primeira leitura com a bomba desconectada.

1. Instale o sensor no vaso e substrato que serão usados. Registre várias leituras ADC com o substrato seco, sem deixar a eletrônica submersa.
2. Regue manualmente, deixe o excesso drenar e aguarde a leitura estabilizar. Registre várias leituras ADC nessa condição úmida.
3. Atualize `SENSOR_SECO` e `SENSOR_MOLHADO` em `config.h` com os valores representativos medidos.
4. Confirme na serial que o percentual vai de perto de 0% na condição seca de referência a perto de 100% na condição úmida de referência, e que a tendência é monotônica.
5. Observe a faixa de umidade que a planta realmente exige. Ajuste `UMIDADE_BOMBA_LIGA` e `UMIDADE_BOMBA_DESLIGA` em `config.h`; mantenha o segundo acima do primeiro.
6. Registre os valores abaixo. Percentual é uma estimativa relativa específica da montagem, não uma medida universal de água no solo.

| Parâmetro | Valor configurado | Leitura/observação real |
|---|---:|---|
| `SENSOR_SECO` | 783 | __________________ |
| `SENSOR_MOLHADO` | 323 | __________________ |
| Liga abaixo de (`UMIDADE_BOMBA_LIGA`) | 40% | __________________ |
| Desliga a partir de (`UMIDADE_BOMBA_DESLIGA`) | 70% | __________________ |

**Resultado:** ☐ aprovado ☐ reprovado — Observações: ______________________________

## 5. Temporização e limite de segurança

Faça primeiro estes ensaios com a bomba desconectada e uma carga de teste no contato do relé. Simule uma leitura seca contínua; não deixe a bomba real ligada em um ensaio de sensor travado.

1. Com umidade abaixo de 40% e água detectada, confirme um pulso de aproximadamente 5 s.
2. Confirme que o relé fica desligado por aproximadamente 30 s antes do próximo pulso.
3. Mantenha uma condição seca simulada. Confirme que o firmware registra até 12 pulsos, soma no máximo 60 s de acionamento e depois desliga o relé.
4. Confirme a indicação `FALHA: LIMITE BOMBA` no OLED e a mensagem de falha na serial. A falha permanece bloqueada até reiniciar a placa após inspeção.
5. Confirme que, ao atingir 70% antes do limite, o ciclo termina e não há novo pulso.
6. Repita o ensaio interrompendo a água do reservatório durante o ciclo; o relé deve desligar imediatamente e aguardar o retorno da água sem perder a contagem de pulsos.

**Resultado:** ☐ aprovado ☐ reprovado — Duração observada do pulso: ______ s — Pausa: ______ s — Observações: ______________________________

## 6. Bomba, fonte, relé e fusível

Antes de conectar a bomba, identifique pela etiqueta ou documentação do fabricante sua tensão, corrente nominal e corrente de partida. Meça a corrente com instrumento adequado, sem exceder a faixa do instrumento. Não estime a corrente de partida apenas pela corrente nominal.

| Verificação elétrica | Valor/resultado |
|---|---|
| Tensão nominal da bomba | __________________ |
| Corrente nominal da bomba | __________________ |
| Corrente de partida medida/documentada | __________________ |
| Corrente da placa, sensores e relé | __________________ |
| Soma de corrente / margem da fonte 5 V, 3 A | __________________ |
| Corrente/tensão DC admitida pelos contatos do relé | __________________ |
| Fusível escolhido e justificativa (bomba, partida e fio) | __________________ |
| Bitola e comprimento dos fios da bomba | __________________ |

O fusível deve proteger a fiação e tolerar a partida normal do motor. Escolha sua corrente e característica somente após conhecer a corrente de partida, a corrente contínua e a capacidade dos fios e contatos. O valor “10 A” impresso no relé não confirma, por si só, que ele seja adequado para esta bomba.

Com as verificações acima concluídas, conecte a bomba usando `COM` e `NO`, com o fusível em série no positivo da alimentação da bomba. Confirme que a bomba só funciona quando o relé fecha e que não há queda de tensão ou reinicialização do ESP8266 durante a partida.

**Resultado:** ☐ aprovado ☐ reprovado — Observações: ______________________________

## 7. Registro final dos ensaios

| Item | Status |
|---|---|
| Validação funcional geral | Confirmada pelo usuário em 12/12/2026; valores e detalhes não informados. |

| Data | Firmware/configuração | Ensaio | Resultado | Observações |
|---|---|---|---|---|
| ____-____-______ | __________________ | __________________ | __________________ | __________________ |
| ____-____-______ | __________________ | __________________ | __________________ | __________________ |
| ____-____-______ | __________________ | __________________ | __________________ | __________________ |

Após cada ajuste de calibração, tempos, limite ou ligações, registre a alteração no [`changelog.md`](changelog.md).
## 8. Rede e painel

1. Sem credenciais Wi-Fi, conecte-se ao AP `Irrigador_CONFIG` com a senha configurada e abra `http://192.168.4.1/`.
2. Cadastre uma rede na primeira posição, salve e confirme após reiniciar que o painel abre pelo IP da rede.
3. Teste a perda de Wi-Fi: o ponto de acesso deve reaparecer e a lógica local da bomba deve continuar respondendo aos sensores.
4. Confira `/api/status` e os comandos `STATUS`, `NET_INFO` e `PUMP_STATUS` pelo navegador, Monitor Serial e UDP 4210.
5. Ajuste o fuso, solicite `NTP_SYNC` e confirme hora/data válidas quando a rede tiver Internet.

**Resultado:** ☐ aprovado ☐ reprovado — IP/SSID: __________________ — Observações: ______________________________

## 9. ArduinoOTA, Prometheus e Home Assistant

- **ArduinoOTA:** depois de uma gravação USB, confirme que `Irrigador` aparece como porta de rede na Arduino IDE e que a atualização não solicita senha. Durante o envio, confira se a barra e o percentual avançam no OLED. Não há upload OTA pelo navegador; mantenha o teste em rede confiável.
- **Prometheus:** ative `/prometheus`, acesse `/metrics`, verifique as séries de solo, reservatório, bomba e falha; importe `/prometheus.yml` no servidor e confirme um scrape.
- Salve uma porta de métricas diferente de 80, confirme que o painel continua na 80, que `/metrics` responde na porta configurada e que o YAML gerado contém o mesmo target/intervalo. Reinicie e confirme a persistência da configuração.
- **Estatísticas/Grafana:** consulte `/api/stats` e confirme JSON válido; compare os valores com `/metrics`. Importe `grafana-dashboard-irrigador.json` no Grafana com a fonte Prometheus configurada; para consultar JSON diretamente, configure Infinity para buscar `http://IP_DO_ESP/api/stats`.
- Confira no dashboard a umidade e seus setpoints, ADC, estados do reservatório/bomba/Wi-Fi/MQTT/NTP, RSSI, uptime, pulsos, tempos configurados e os históricos dos contadores.
- **Histórico de falhas:** consulte `/api/faults` e `FAULTS` pela Serial/UDP; confirme que os eventos permanecem após reinicialização e que a contagem/ordem circular funciona após mais de 48 eventos. Confirme que `RESET_STATS` não apaga o log.
- Confirme em `/metrics` `irrigador_fault_history_total` e `irrigador_fault_events_retained{code=...}` e confira o gráfico de falhas recentes no dashboard.
- Simule inicialização sem OLED e confirme que o controle local continua ativo e que `OLED_UNAVAILABLE` aparece no log. Faça o mesmo para perda/restauração de Wi-Fi/MQTT e ADC saturado, verificando os eventos e respectivas recuperações.
- Envie `RESET_STATS` via UDP na porta 4210 e confirme a resposta, os campos zerados no JSON e as métricas zeradas. Reinicie o ESP e confirme que permanecem zeradas. Confirme que enviar o mesmo texto pela Serial ou HTTP não zera os contadores.
- **Home Assistant:** configure o broker MQTT, confirme conexão, descoberta das seis entidades (incluindo o bot\u00e3o NTP) e atualização de estados. Desconecte o broker e confira que a irrigação local continua funcionando.
- **Home Assistant reservatório:** confirme que a entidade mostra `Cheio` com água e `Vazio` sem água, sem usar molhado/seco.
- **OLED:** confirme a sequência das quatro telas com FLASH. Após 30 s sem toque, confirme que apaga. Pressione FLASH e confira que a mesma página acende por 30 s. O toque seguinte deve avançar a página e renovar o tempo.
- **Historico:** conclua uma irrigacao e confira data/hora/umidade em /historico, /api/history e no comando HISTORY via UDP; reinicie o ESP e confirme que a entrada persiste.

**OTA:** ☐ aprovado ☐ reprovado — **Prometheus:** ☐ aprovado ☐ reprovado — **Home Assistant:** ☐ aprovado ☐ reprovado

Observações/versões: ______________________________________________________________________

## 10. Faixa de umidade do lírio-da-paz

- Confirme que a bomba inicia abaixo de 40% e conclui o ciclo ao atingir 70%.
- Confira a classificação no OLED e na web: crítico abaixo de 25%, seco abaixo de 40%, ideal entre 45% e 70%, úmido até 80% e encharcado acima de 80%.
- Registre leituras do sensor no substrato usado. Os percentuais são relativos à calibração local e não medem diretamente o teor volumétrico de água.

**Resultado:** aprovado / reprovado - leituras e observações: ____________________________________

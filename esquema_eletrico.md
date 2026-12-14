# Esquemas elétricos do Irrigador

Diagramas de referência para a placa ESP8266 HW-364A, o sensor de umidade do solo, o sensor de nível XKC-Y25-PNP, o buzzer passivo e o módulo de relé da bomba.

> **Antes de energizar:** confira os rótulos `DC+`, `DC-`, `IN`, `NC`, `COM` e `NO` impressos no seu módulo. A posição física dos bornes pode variar entre revisões. O firmware usa disparo ativo em nível alto (`H`) e pressupõe que o módulo reconheça o sinal de 3,3 V do ESP8266.

## Alimentação e distribuição

A fonte externa regulada de 5 V / 3 A alimenta o pino `5V` da placa, o módulo de relé e o sensor de nível. Distribua os fios diretamente nos terminais da fonte: a corrente da bomba não deve percorrer as trilhas ou os pinos da placa.

```mermaid
flowchart TB
    psu["Fonte externa 5 V / 3 A"]
    esp["ESP8266 HW-364A"]
    relay["Módulo relé: DC+ / DC-"]
    level["XKC-Y25-PNP: VCC / GND"]
    ground["GND comum de controle"]

    psu -->|+5 V em derivação| esp
    psu -->|+5 V| relay
    psu -->|+5 V| level
    psu -->|0 V| ground
    ground --> esp
    ground --> relay
    ground --> level
```

O positivo vai ao pino `5V` do ESP8266, ao borne `DC+` do relé e ao `VCC` do XKC. O negativo vai aos respectivos GNDs. Não conecte essa fonte ao pino `3V3`. Evite alimentar o pino `5V` pela fonte externa e pelo USB ao mesmo tempo, salvo se o esquema da revisão da placa confirmar proteção contra retorno de corrente.

## Sensores e sinal do relé

O **Capacitive Soil Moisture Sensor V2.0.0** aceita alimentação de 3,3 a 5 V; conecte `GND` ao terra comum. Sua saída analógica especificada de 0 a 3 V vai a `A0` somente se a faixa de entrada da revisão da HW-364A permitir. O ADC do ESP8266 sem divisor suporta até 1 V; se esse for o limite de `A0`, use divisor externo de 20 kΩ em série e 10 kΩ para GND. A calibração registrada é 795 (seco) e 340 (molhado), válida para a tensão usada na medição. O OLED integrado comunica-se por I²C em `D5`/`D6`; o XKC fornece o sinal de presença de água em `D2`; e `D7` controla a entrada `IN` do relé. O resistor de 20 kΩ do divisor do sensor de nível permanece entre `D2` e GND para manter o sinal baixo quando o sensor estiver desconectado.

```mermaid
flowchart TB
    soil["Sensor de solo AO"] -->|sinal analógico| a0["ESP8266 A0"]
    oled["OLED SSD1306"] <-->|SDA D5 / SCL D6| esp["ESP8266"]
    xout["XKC OUT"] -->|10 kΩ em série| d2["Nó D2 / GPIO4"]
    d2 -->|20 kΩ pull-down| gnd["GND comum"]
    d2 --> esp
    esp -->|D7 / GPIO13| in["Relé IN"]
    rplus["Relé DC+"] ---|5 V| psu["Fonte externa"]
    rminus["Relé DC-"] ---|GND| gnd
    jumper["Jumper do relé em H"] -.-> in
    in -->|10 kΩ recomendado| gnd
```

No XKC-Y25-PNP, use `VCC` em 5 V, `GND` em GND comum e `OUT` pelo divisor `10 kΩ`/`20 kΩ` descrito em [`pinout.md`](pinout.md). Deixe o fio `M` isolado para a configuração normalmente aberta documentada. Confirme a tensão no nó de D2 antes de conectar a placa.

## Buzzer passivo

O buzzer não é alimentado diretamente pelo GPIO. O transistor NPN faz o chaveamento; a tensão no terminal positivo do buzzer deve respeitar a especificação do componente. O firmware toca 2,5 kHz por 180 ms a cada 5 s para solo seco e, com prioridade, 1 kHz por 500 ms a cada 2 s quando falta água no reservatório.

```mermaid
flowchart TB
    d1["ESP8266 D1 / GPIO5"] -->|1 kΩ| base["Base NPN"]
    base -->|10 kΩ pull-down| gnd["GND comum"]
    emitter["Emissor NPN"] --> gnd
    collector["Coletor NPN"] -->|chaveia lado negativo| buzminus["Buzzer -"]
    buzplus["Buzzer +"] -->|tensão nominal do buzzer| supply["Alimentação compatível"]
    supply --> gnd
```

Confira o pinout do transistor usado. Se o buzzer for magnético/indutivo, confirme o tipo antes de instalar um diodo de supressão; buzzer piezoelétrico normalmente não precisa desse diodo.

## Contatos do relé e bomba DC de 5 V

O desenho abaixo usa `COM` e `NO` para manter a bomba desligada quando a bobina do relé está desenergizada. `NC` fica sem ligação. A corrente da bomba sai diretamente da fonte e passa pelos contatos do relé.

```mermaid
flowchart TB
    psuplus["Fonte +5 V"] --> fuse["Fusível adequado à bomba"]
    fuse --> com["Relé COM"]
    com -->|fecha somente com relé energizado| no["Relé NO"]
    no --> pumpplus["Bomba + 5 V"]
    pumpminus["Bomba -"] --> psuminus["Fonte GND / 0 V"]
    nc["Relé NC"] -.->|não conectar| unused["Isolado"]
```

Este esquema só vale se a bomba for de **5 V DC**. A fonte de 3 A precisa suportar a soma das cargas e, principalmente, a corrente de partida da bomba. Se a bomba tiver outra tensão, use uma fonte compatível para ela e comute essa alimentação por `COM`/`NO`. Para uma bomba de rede 127/220 V, este diagrama não se aplica.

## Lógica de controle implementada

```mermaid
flowchart TD
    read["Ler umidade e nível"] --> water{"Água detectada?"}
    water -->|não| off["Desligar relé e aguardar água"]
    water -->|sim| start{"Ciclo ativo ou umidade abaixo de 40%?"}
    start -->|não| idle["Manter bomba desligada"]
    start -->|sim| target{"Umidade chegou a 70%?"}
    target -->|sim| done["Encerrar ciclo e desligar"]
    target -->|nao| pulse["Ligar bomba por 5 s"]
    pulse --> limit{"12 pulsos atingidos?"}
    limit -->|não| soak["Desligar e aguardar 30 s"]
    soak --> read
    limit -->|sim e abaixo de 70%| fault["Desligar e sinalizar falha"]
```

Para o lírio-da-paz, o ciclo começa abaixo de 40% e repete pulsos de 5 s, com 30 s de absorção entre eles, até atingir 70%. Há um limite de 12 pulsos por ciclo (até 60 s totais de acionamento). Se o limite for atingido sem alcançar o alvo, o relé desliga e o firmware sinaliza falha no OLED e na serial; a falha fica travada até reiniciar a placa após inspeção. A falta de água desliga o relé imediatamente; quando a água voltar, o ciclo pode continuar se a umidade ainda estiver abaixo do alvo e o limite não tiver sido atingido. O relé é configurado como desligado durante a inicialização.

> A capacidade nominal de 3 A da fonte não substitui a verificação da corrente real de partida da bomba, da bitola dos fios e do fusível. O firmware ainda precisa ser compilado e validado em bancada antes de conectar a bomba.

## Conectividade e serviços

As integrações usam a rede Wi-Fi e não alteram a ligação dos sensores, do buzzer ou do relé. O controle da bomba continua no firmware local.

```mermaid
flowchart TB
    irrigador["ESP8266 Irrigador"]
    rede["Rede Wi-Fi local"]
    painel["Painel e comandos HTTP"]
    ntp["Servidores NTP"]
    mqtt["Broker MQTT / Home Assistant"]
    prom["Prometheus: scrape /metrics"]
    ide["Arduino IDE: ArduinoOTA"]

    irrigador <--> rede
    rede --> painel
    rede --> ntp
    rede --> mqtt
    rede --> prom
    rede --> ide
```

O portal de cadastro é acessado diretamente pelo AP WPA2 `Irrigador_CONFIG`. O endpoint Prometheus opera na porta 80; comandos UDP usam a porta 4210; ArduinoOTA depende de Wi-Fi e mDNS. A página `/ota` apenas documenta a atualização pela IDE e não recebe binários. Detalhes e restrições de segurança estão em [configuracao_web.md](configuracao_web.md).

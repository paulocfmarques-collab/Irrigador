#pragma once

#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <DNSServer.h>
#include <WiFiUdp.h>
#include <ArduinoOTA.h>
#include <memory>
#include <time.h>
#include "IrrigadorSettings.h"
#include "HistoricoIrrigacao.h"
#include "PrometheusSettings.h"
#include "EstatisticasIrrigacao.h"
#include "HistoricoFalhas.h"
#include "HomeAssistantIrrigador.h"
#include "DisplayOLED.h"

extern bool otaEmAndamento;
extern bool oledDisponivel;

const char IRRIGADOR_DASHBOARD[] PROGMEM = R"IRRIGADOR(
<!doctype html><html lang="pt-BR"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><meta name="theme-color" content="#10251c"><title>Irrigador</title>
<style>
:root{color-scheme:dark;--bg:#0b1511;--card:#14241d;--line:#294237;--text:#edf7ef;--muted:#a9c0b0;--green:#7ee0a1;--yellow:#ffd166;--red:#ff7777}*{box-sizing:border-box}body{margin:0;background:linear-gradient(150deg,#10251c,var(--bg) 60%);color:var(--text);font:16px system-ui,Segoe UI,Arial,sans-serif}main{max-width:1000px;margin:auto;padding:24px}header{display:flex;align-items:center;justify-content:space-between;gap:12px;flex-wrap:wrap}h1{margin:0;font-size:clamp(1.8rem,5vw,2.6rem)}h2{font-size:1.15rem;margin:0 0 14px}.muted{color:var(--muted)}nav{display:flex;flex-wrap:wrap;gap:8px}a,button{color:var(--text);background:#20372c;border:1px solid var(--line);border-radius:10px;padding:10px 13px;text-decoration:none;font:inherit;cursor:pointer}a:hover,button:hover{border-color:var(--green)}.grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(220px,1fr));gap:14px;margin:20px 0}.card{background:rgba(20,36,29,.94);border:1px solid var(--line);border-radius:16px;padding:18px;box-shadow:0 8px 26px #0003}.value{font-size:2rem;font-weight:700;color:var(--green)}.row{display:flex;justify-content:space-between;gap:10px;border-top:1px solid var(--line);padding:10px 0}.pill{display:inline-block;padding:4px 9px;border-radius:99px;background:#20372c}.ok{color:var(--green)}.warn{color:var(--yellow)}.bad{color:var(--red)}input{width:100%;padding:11px;margin:6px 0 14px;border-radius:8px;border:1px solid var(--line);background:#0c1812;color:var(--text)}label{display:block;color:var(--muted)}.actions{display:flex;gap:8px;flex-wrap:wrap}.command{display:flex;gap:8px}.command input{flex:1}.small{font-size:.88rem}pre{white-space:pre-wrap;color:var(--muted)}footer{padding:14px;color:var(--muted);font-size:.85rem}
</style></head><body><main>
<header><div><div class="muted">ESP8266 HW-364A</div><h1>Irrigador</h1></div><nav><a href="/config">Wi-Fi e relógio</a><a href="/homeassistant">Home Assistant</a><a href="/prometheus">Prometheus</a><a href="/ota">OTA pela IDE</a></nav></header>
<div class="grid">
<section class="card"><h2>Umidade do solo</h2><div class="value" id="humidity">--%</div><div class="row"><span>Leitura ADC</span><strong id="adc">--</strong></div><div class="row"><span>Estado</span><strong id="soil">--</strong></div></section>
<section class="card"><h2>Irrigação</h2><div class="row"><span>Bomba</span><strong id="pump">--</strong></div><div class="row"><span>Reservatório</span><strong id="tank">--</strong></div><div class="row"><span>Pulsos no ciclo</span><strong id="pulses">--</strong></div><div class="row"><span>Falha</span><strong id="fault">--</strong></div></section>
<section class="card"><h2>Relógio</h2><div class="value" id="clock">--:--:--</div><div id="date" class="muted">Aguardando NTP</div><div class="row"><span>Sincronização</span><strong id="ntp">--</strong></div><button onclick="cmd('NTP_SYNC')">Sincronizar agora</button></section>
<section class="card"><h2>Rede</h2><div class="row"><span>Estado</span><strong id="wifi">--</strong></div><div class="row"><span>SSID</span><strong id="ssid">--</strong></div><div class="row"><span>IP</span><strong id="ip">--</strong></div><div class="row"><span>Sinal</span><strong id="rssi">--</strong></div><div class="row"><span>MQTT</span><strong id="mqtt">--</strong></div></section>
</div>
<section class="card"><h2>Comandos de diagnóstico</h2><div class="command"><input id="command" maxlength="255" placeholder="HELP, STATUS, TIME, SOIL, TANK..." aria-label="Comando"><button onclick="sendCommand()">Enviar</button></div><pre id="reply">Comandos aceitos também pela serial e UDP 4210.</pre><div class="actions"><button onclick="cmd('STATUS')">STATUS</button><button onclick="cmd('NET_INFO')">NET_INFO</button><button onclick="cmd('PUMP_STATUS')">PUMP_STATUS</button><button onclick="cmd('FAULTS')">FAULTS</button></div></section>
<footer>Atualização automática a cada 3 s. O painel não oferece acionamento manual da bomba; o intertravamento e os limites permanecem no firmware.</footer>
</main><script>
const $=id=>document.getElementById(id);async function cmd(command){try{const r=await fetch('/api/command',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body:new URLSearchParams({command})});$('reply').textContent=await r.text()}catch(e){$('reply').textContent='Falha de comunicação com o irrigador.'}}
async function sendCommand(){const input=$('command');if(input.value.trim()){await cmd(input.value.trim());input.value=''}}$('command').addEventListener('keydown',e=>{if(e.key==='Enter')sendCommand()});
async function update(){try{const r=await fetch('/api/status',{cache:'no-store'});if(!r.ok)throw Error();const d=await r.json();$('humidity').textContent=d.soil.humidity+'%';$('adc').textContent=d.soil.adc;$('soil').textContent=d.soil.state;$('pump').textContent=d.pump.on?'LIGADA':'DESLIGADA';$('pump').className=d.pump.on?'ok':'muted';$('tank').textContent=d.tank.present?'ÁGUA OK':'SEM ÁGUA';$('tank').className=d.tank.present?'ok':'warn';$('pulses').textContent=d.pump.pulses+' / '+d.pump.limit;$('fault').textContent=d.pump.fault?'LIMITE ATINGIDO':'Nenhuma';$('fault').className=d.pump.fault?'bad':'ok';$('wifi').textContent=d.network.connected?'Conectado':'Portal / reconectando';$('ssid').textContent=d.network.ssid||d.network.ap;$('ip').textContent=d.network.ip;$('rssi').textContent=d.network.connected?d.network.rssi+' dBm':'--';$('mqtt').textContent=d.home_assistant;$('ntp').textContent=d.clock.valid?'Sincronizado':'Aguardando rede/NTP';if(d.clock.valid){const date=new Date((d.clock.epoch+(d.clock.offset+(d.clock.dst?1:0))*3600)*1000);$('clock').textContent=date.toLocaleTimeString('pt-BR',{timeZone:'UTC',hour12:false});$('date').textContent=date.toLocaleDateString('pt-BR',{timeZone:'UTC',weekday:'long',day:'2-digit',month:'long',year:'numeric'})}else{$('clock').textContent='--:--:--';$('date').textContent='Aguardando NTP'}}catch(e){$('wifi').textContent='Sem resposta'}}update();setInterval(update,3000);
</script></body></html>
)IRRIGADOR";

class IrrigadorWeb
{
  public:
    IrrigadorWeb(IrrigadorSettings& armazenamento, HomeAssistantIrrigador& homeAssistant,
                  HistoricoIrrigacao& historicoIrrigacao, PrometheusSettings& prometheusSettings,
                  EstatisticasIrrigacao& estatisticasIrrigacao,
                  HistoricoFalhas& historicoDeFalhas, DisplayOLED& displayOLED)
        : settings(armazenamento), ha(homeAssistant), historico(historicoIrrigacao),
          prometheus(prometheusSettings), estatisticas(estatisticasIrrigacao),
          falhas(historicoDeFalhas), oled(displayOLED)
    {
    }

    bool begin()
    {
        if (!settings.begin())
        {
            Serial.println(F("[CFG] Falha ao iniciar EEPROM."));
            registrarEventoFalha(CodigoFalhaIrrigador::CONFIGURACAO_INDISPONIVEL);
            return false;
        }
        if (!historico.begin())
        {
            Serial.println(F("[HIST] Falha ao iniciar historico persistente."));
            registrarEventoFalha(CodigoFalhaIrrigador::HISTORICO_IRRIGACAO_INDISPONIVEL);
        }
        if (!prometheus.begin())
        {
            Serial.println(F("[PROM] Falha ao iniciar configuracao Prometheus."));
            registrarEventoFalha(CodigoFalhaIrrigador::CONFIG_PROMETHEUS_INDISPONIVEL);
        }
        if (!estatisticas.begin())
        {
            Serial.println(F("[STATS] Falha ao iniciar estatisticas persistentes."));
            registrarEventoFalha(CodigoFalhaIrrigador::ESTATISTICAS_INDISPONIVEIS);
        }
        instanciaWeb() = this;
        WiFi.persistent(false);
        WiFi.setAutoReconnect(false);
        WiFi.hostname(Config::NOME_DISPOSITIVO);
        WiFi.mode(WIFI_AP_STA);
        iniciarPortal();
        configurarRotas();
        server.begin();
        aplicarPortaMetricas();
        iniciarUdp();

        ArduinoOTA.setHostname(Config::NOME_DISPOSITIVO);
        ArduinoOTA.setPort(8266);
        ArduinoOTA.onStart([]() {
            otaEmAndamento = true;
            if (oledDisponivel)
                instanciaWeb()->oled.mostrarProgressoOTA(0);
            Serial.println(F("[OTA] Atualizacao ArduinoOTA iniciada; bomba suspensa."));
        });
        ArduinoOTA.onEnd([]() {
            if (oledDisponivel)
                instanciaWeb()->oled.mostrarStatusOTA("Concluida");
            Serial.println(F("[OTA] Atualizacao concluida; reiniciando."));
        });
        ArduinoOTA.onProgress([](unsigned int atual, unsigned int total) {
            static uint8_t anterior = 255;
            const uint8_t percentual = total ? static_cast<uint8_t>((uint64_t(atual) * 100) / total) : 0;
            if (percentual != anterior)
            {
                anterior = percentual;
                if (oledDisponivel)
                    instanciaWeb()->oled.mostrarProgressoOTA(percentual);
                Serial.printf("[OTA] %u%%\n", percentual);
            }
        });
        ArduinoOTA.onError([](ota_error_t erro) {
            otaEmAndamento = false;
            if (oledDisponivel)
                instanciaWeb()->oled.mostrarStatusOTA("Falha");
            instanciaWeb()->registrarEventoFalha(CodigoFalhaIrrigador::OTA_FALHOU,
                                                 static_cast<int16_t>(erro));
            Serial.printf("[OTA] Erro: %u\n", erro);
        });

        ha.begin(solicitarSyncNtpMqtt);
        indiceProximaRede = 0;
        if (!iniciarProximaRede())
            Serial.println(F("[WIFI] Sem redes salvas; portal de configuracao ativo."));
        Serial.printf("[WEB] Painel: http://%s/  Portal: http://%s/\n",
                      WiFi.softAPIP().toString().c_str(), WiFi.softAPIP().toString().c_str());
        Serial.printf("[UDP] Comandos na porta %u.\n", Config::PORTA_COMANDOS_UDP);
        return true;
    }

    void loop(int adc, int umidade, bool agua, bool bomba, bool falha, uint8_t pulsos)
    {
        estadoAdc = adc;
        estadoUmidade = umidade;
        aguaPresente = agua;
        bombaLigada = bomba;
        falhaIrrigacao = falha;
        pulsosCiclo = pulsos;

        server.handleClient();
        if (metricsServer)
            metricsServer->handleClient();
        if (portalAtivo)
            dns.processNextRequest();
        processarSerial();
        processarUdp();
        atualizarRede();
        ha.update(estadoAdc, estadoUmidade, aguaPresente, bombaLigada, falhaIrrigacao);
        if (WiFi.status() == WL_CONNECTED)
            ArduinoOTA.handle();
        if (reinicioAgendado && static_cast<int32_t>(millis() - reiniciarEm) >= 0)
            ESP.restart();
        if (portaMetricasPendente && millis() - instanteSalvarPortaMetricas >= 1000UL)
            aplicarPortaMetricas();
    }

    bool wifiConectado() const { return WiFi.status() == WL_CONNECTED; }
    String ssidAtual() const { return wifiConectado() ? WiFi.SSID() : String(Config::NOME_PORTAL); }
    String ipAtual() const { return wifiConectado() ? WiFi.localIP().toString() : WiFi.softAPIP().toString(); }
    int rssiAtual() const { return wifiConectado() ? WiFi.RSSI() : 0; }
    String statusMqtt() { return ha.status(); }
    bool ntpValido() const { return horaValida(); }
    bool registrarEventoFalha(CodigoFalhaIrrigador codigo, int16_t detalhe = 0)
    {
        const bool salvo = falhas.registrar(codigo, detalhe, epochAtual());
        if (!salvo)
            Serial.println(F("[FALHAS] Falha ao persistir evento; consulte a serial."));
        return salvo;
    }
    String horaAtual() const { return horaTexto(); }
    String dataAtual() const { return dataTexto(); }
    int fusoAtual() const { return settings.dados.fuso; }
    bool dstAtivo() const { return settings.dados.horarioVerao != 0; }
    uint32_t epochAtual() const { return horaValida() ? static_cast<uint32_t>(time(nullptr)) : 0; }
    HistoricoIrrigacao& historicoIrrigacao() { return historico; }
    PrometheusSettings& configuracaoPrometheus() { return prometheus; }
    EstatisticasIrrigacao& estatisticasIrrigacao() { return estatisticas; }
    bool registrarIrrigacao(uint8_t umidade) { return historico.adicionar(epochAtual(), umidade); }

  private:
    IrrigadorSettings& settings;
    HomeAssistantIrrigador& ha;
    HistoricoIrrigacao& historico;
    PrometheusSettings& prometheus;
    EstatisticasIrrigacao& estatisticas;
    HistoricoFalhas& falhas;
    DisplayOLED& oled;
    ESP8266WebServer server{80};
    std::unique_ptr<ESP8266WebServer> metricsServer;
    DNSServer dns;
    WiFiUDP udp;
    int estadoAdc = 0;
    int estadoUmidade = 0;
    bool aguaPresente = false;
    bool bombaLigada = false;
    bool falhaIrrigacao = false;
    uint8_t pulsosCiclo = 0;
    uint8_t indiceProximaRede = 0;
    int8_t indiceTentativa = -1;
    int8_t ultimaRedeConectada = -1;
    uint32_t inicioTentativa = 0;
    uint32_t proximaRodadaRede = 0;
    uint32_t desconectadoDesde = 0;
    uint32_t reiniciarEm = 0;
    bool tentativaAtiva = false;
    bool portalAtivo = false;
    bool conectadoAnteriormente = false;
    bool reinicioAgendado = false;
    uint16_t activeMetricsPort = 80;
    uint32_t instanteSalvarPortaMetricas = 0;
    bool portaMetricasPendente = false;
    String linhaSerial;
    bool descartarLinha = false;

    static IrrigadorWeb*& instanciaWeb()
    {
        static IrrigadorWeb* instancia = nullptr;
        return instancia;
    }

    static void solicitarSyncNtpMqtt()
    {
        if (instanciaWeb())
            instanciaWeb()->sincronizarNtpInterno();
    }

    void sincronizarNtpInterno()
    {
        if (WiFi.status() == WL_CONNECTED)
            configurarRelogio();
    }

    static String escaparJson(String valor)
    {
        valor.replace("\\", "\\\\");
        valor.replace("\"", "\\\"");
        valor.replace("\r", "");
        valor.replace("\n", "\\n");
        return valor;
    }

    static String escaparHtml(String valor)
    {
        valor.replace("&", "&amp;");
        valor.replace("\"", "&quot;");
        valor.replace("<", "&lt;");
        valor.replace(">", "&gt;");
        valor.replace("'", "&#39;");
        return valor;
    }

    void iniciarPortal()
    {
        WiFi.mode(WIFI_AP_STA);
        if (WiFi.softAP(Config::NOME_PORTAL, Config::SENHA_PORTAL, 1, false, 4))
        {
            portalAtivo = true;
            dns.start(53, "*", WiFi.softAPIP());
            Serial.printf("[PORTAL] SSID=%s IP=%s\n", Config::NOME_PORTAL,
                          WiFi.softAPIP().toString().c_str());
        }
        else
            Serial.println(F("[PORTAL] Falha ao iniciar ponto de acesso."));
    }

    void encerrarPortal()
    {
        if (!portalAtivo)
            return;
        dns.stop();
        WiFi.softAPdisconnect(true);
        WiFi.mode(WIFI_STA);
        portalAtivo = false;
        Serial.println(F("[PORTAL] Encerrado; dispositivo conectado a rede Wi-Fi."));
    }

    bool iniciarProximaRede()
    {
        for (uint8_t tentativas = 0; tentativas < 5; ++tentativas)
        {
            const uint8_t indice = indiceProximaRede;
            indiceProximaRede = static_cast<uint8_t>((indiceProximaRede + 1) % 5);
            if (settings.dados.ssid[indice][0] == '\0')
                continue;
            WiFi.mode(WIFI_AP_STA);
            WiFi.disconnect(false);
            WiFi.begin(settings.dados.ssid[indice], settings.dados.senhaWifi[indice]);
            indiceTentativa = indice;
            inicioTentativa = millis();
            tentativaAtiva = true;
            Serial.printf("[WIFI] Tentando rede salva %u: %s\n", indice + 1,
                          settings.dados.ssid[indice]);
            return true;
        }
        tentativaAtiva = false;
        indiceTentativa = -1;
        proximaRodadaRede = millis() + 600000UL;
        return false;
    }

    void atualizarRede()
    {
        const bool conectada = WiFi.status() == WL_CONNECTED;
        if (conectada)
        {
            if (!conectadoAnteriormente)
            {
                conectadoAnteriormente = true;
                desconectadoDesde = 0;
                tentativaAtiva = false;
                if (indiceTentativa >= 0)
                    ultimaRedeConectada = indiceTentativa;
                indiceTentativa = -1;
                Serial.printf("[WIFI] Conectado: %s, IP %s, RSSI %d dBm\n", WiFi.SSID().c_str(),
                              WiFi.localIP().toString().c_str(), WiFi.RSSI());
                configurarRelogio();
                ArduinoOTA.begin();
                encerrarPortal();
                iniciarUdp();
            }
            return;
        }

        if (conectadoAnteriormente)
        {
            conectadoAnteriormente = false;
            desconectadoDesde = millis();
            proximaRodadaRede = millis() + 600000UL;
            indiceProximaRede = ultimaRedeConectada >= 0
                                    ? static_cast<uint8_t>((ultimaRedeConectada + 1) % 5)
                                    : 0;
            iniciarPortal();
            iniciarUdp();
            Serial.println(F("[WIFI] Conexao perdida; portal ativo e nova tentativa em 10 min."));
        }

        if (tentativaAtiva && millis() - inicioTentativa >= 12000UL)
        {
            WiFi.disconnect(false);
            tentativaAtiva = false;
            if (!iniciarProximaRede())
                Serial.println(F("[WIFI] Nenhuma rede restante; nova rodada em 10 min."));
        }
        else if (!tentativaAtiva && static_cast<int32_t>(millis() - proximaRodadaRede) >= 0)
        {
            Serial.println(F("[WIFI] Nova rodada de conexao."));
            iniciarProximaRede();
        }
    }

    void configurarRelogio()
    {
        const long fusoSegundos = static_cast<long>(settings.dados.fuso) * 3600L;
        const int dstSegundos = settings.dados.horarioVerao ? 3600 : 0;
        configTime(fusoSegundos, dstSegundos, "a.st1.ntp.br", "pool.ntp.org", "time.nist.gov");
        Serial.println(F("[NTP] Sincronizacao solicitada."));
    }

    void iniciarUdp()
    {
        udp.stop();
        if (!udp.begin(Config::PORTA_COMANDOS_UDP))
            Serial.println(F("[UDP] Falha ao abrir porta de comandos."));
    }

    bool horaValida() const { return time(nullptr) >= 1483228800; }

    String horaTexto() const
    {
        if (!horaValida())
            return "--:--:--";
        time_t agora = time(nullptr);
        struct tm local;
        localtime_r(&agora, &local);
        char buffer[16];
        strftime(buffer, sizeof(buffer), "%H:%M:%S", &local);
        return String(buffer);
    }

    String dataTexto() const
    {
        if (!horaValida())
            return "--/--/----";
        time_t agora = time(nullptr);
        struct tm local;
        localtime_r(&agora, &local);
        char buffer[20];
        strftime(buffer, sizeof(buffer), "%d/%m/%Y", &local);
        return String(buffer);
    }

    static bool parseInteiro(const String& texto, long minimo, long maximo, long& saida)
    {
        if (!texto.length())
            return false;
        char* fim = nullptr;
        saida = strtol(texto.c_str(), &fim, 10);
        return fim != texto.c_str() && *fim == '\0' && saida >= minimo && saida <= maximo;
    }

    void configurarRotas()
    {
        server.on("/", HTTP_GET, [this]() {
            server.sendHeader("Cache-Control", "no-store");
            String html = FPSTR(IRRIGADOR_DASHBOARD);
            html.replace("</nav>", "<a href='/historico'>Historico</a><a href='/falhas'>Falhas</a></nav>");
            server.send(200, "text/html; charset=utf-8", html);
        });
        server.on("/api/status", HTTP_GET, [this]() { responderStatus(); });
        server.on("/api/stats", HTTP_GET, [this]() { responderEstatisticasJson(); });
        server.on("/api/faults", HTTP_GET, [this]() { responderFalhasJson(); });
        server.on("/falhas", HTTP_GET, [this]() { paginaFalhas(); });
        server.on("/api/history", HTTP_GET, [this]() { responderHistoricoJson(); });
        server.on("/historico", HTTP_GET, [this]() { paginaHistorico(); });
        server.on("/api/command", HTTP_POST, [this]() { comandoWeb(); });
        server.on("/config", HTTP_GET, [this]() { server.send(200, "text/html; charset=utf-8", paginaRedes()); });
        server.on("/salvar", HTTP_POST, [this]() { salvarRedes(); });
        server.on("/set_fuso", HTTP_POST, [this]() { salvarFuso(); });
        server.on("/ntp_sync", HTTP_POST, [this]() {
            if (WiFi.status() != WL_CONNECTED)
                server.send(503, "text/plain; charset=utf-8", "Conecte a uma rede com Internet para sincronizar o relogio.");
            else { configurarRelogio(); server.send(202, "text/plain; charset=utf-8", "Sincronizacao NTP solicitada."); }
        });
        server.on("/homeassistant", HTTP_GET, [this]() { paginaHomeAssistant(); });
        server.on("/homeassistant", HTTP_POST, [this]() { salvarHomeAssistant(); });
        server.on("/prometheus", HTTP_GET, [this]() { paginaPrometheus(); });
        server.on("/prometheus", HTTP_POST, [this]() { salvarPrometheus(); });
        server.on("/api/prometheus/config", HTTP_GET, [this]() { responderConfigPrometheus(); });
        server.on("/api/prometheus/config", HTTP_POST, [this]() { salvarConfigPrometheusApi(); });
        server.on("/prometheus.yml", HTTP_GET, [this]() { baixarConfigPrometheus(); });
        server.on("/metrics", HTTP_GET, [this]() {
            if (activeMetricsPort == 80)
                responderMetricas(server);
            else
                server.send(404, "text/plain; version=0.0.4", "# use the configured metrics port\n");
        });
        server.on("/ota", HTTP_GET, [this]() { paginaOtaIde(); });
        server.on("/reboot", HTTP_POST, [this]() {
            server.send(200, "text/plain; charset=utf-8", "Reinicializacao agendada.");
            agendarReinicio(800);
        });
        server.on("/reset_wifi", HTTP_POST, [this]() {
            settings.clearNetworks();
            server.send(200, "text/plain; charset=utf-8", "Redes apagadas. Reiniciando no portal de configuracao.");
            agendarReinicio(1000);
        });
        server.onNotFound([this]() {
            if (portalAtivo)
            {
                server.sendHeader("Location", String("http://") + WiFi.softAPIP().toString() + "/config", true);
                server.send(302, "text/plain", "Redirecionando para configuracao.");
            }
            else server.send(404, "text/plain; charset=utf-8", "Rota nao encontrada.");
        });
    }

    void responderStatus()
    {
        const bool conectada = WiFi.status() == WL_CONNECTED;
        const String ssid = conectada ? WiFi.SSID() : "";
        const String ip = conectada ? WiFi.localIP().toString() : WiFi.softAPIP().toString();
        const long epoch = horaValida() ? static_cast<long>(time(nullptr)) : 0;
        String json = "{\"soil\":{\"adc\":" + String(estadoAdc) + ",\"humidity\":" +
                      String(estadoUmidade) + ",\"state\":\"" +
                      (estadoUmidade < Config::LIMITE_MUITO_SECO ? "CRITICO" :
                       estadoUmidade < Config::LIMITE_SECO ? "SECO" :
                       estadoUmidade < Config::LIMITE_IDEAL_INICIO ? "ABAIXO IDEAL" :
                       estadoUmidade < Config::LIMITE_IDEAL ? "IDEAL" :
                       estadoUmidade <= Config::LIMITE_ENCHARCADO ? "UMIDO" : "ENCHARCADO") +
                      "\"},\"tank\":{\"present\":" + String(aguaPresente ? "true" : "false") +
                      "},\"pump\":{\"on\":" + String(bombaLigada ? "true" : "false") +
                      ",\"fault\":" + String(falhaIrrigacao ? "true" : "false") +
                      ",\"pulses\":" + String(pulsosCiclo) + ",\"limit\":" +
                      String(Config::MAX_PULSOS_BOMBA_POR_CICLO) + "},\"network\":{\"connected\":" +
                      String(conectada ? "true" : "false") + ",\"ssid\":\"" + escaparJson(ssid) +
                      "\",\"ip\":\"" + ip + "\",\"ap\":\"" + Config::NOME_PORTAL +
                      "\",\"rssi\":" + String(conectada ? WiFi.RSSI() : 0) +
                      "},\"clock\":{\"valid\":" + String(horaValida() ? "true" : "false") +
                      ",\"epoch\":" + String(epoch) + ",\"offset\":" + String(settings.dados.fuso) +
                      ",\"dst\":" + String(settings.dados.horarioVerao ? "true" : "false") +
                      ",\"date\":\"" + dataTexto() + "\",\"time\":\"" + horaTexto() +
                      "\",\"ntp\":\"" + (conectada ? (horaValida() ? "OK" : "AGUARDANDO") : "SEM WIFI") +
                      "\"},\"home_assistant\":\"" + ha.status() + "\"}";
        server.sendHeader("Cache-Control", "no-store");
        server.send(200, "application/json; charset=utf-8", json);
    }

    void responderEstatisticasJson()
    {
        server.sendHeader("Cache-Control", "no-store");
        server.send(200, "application/json; charset=utf-8", estatisticas.json());
    }

    void responderFalhasJson()
    {
        server.sendHeader("Cache-Control", "no-store");
        server.send(200, "application/json; charset=utf-8", falhas.json());
    }

    void paginaFalhas()
    {
        String html = F("<!doctype html><html lang='pt-BR'><meta charset='utf-8'><meta name='viewport' content='width=device-width,initial-scale=1'><title>Historico de falhas</title><style>body{font:16px system-ui;max-width:1000px;margin:24px auto;padding:0 16px;background:#0b1511;color:#edf7ef}section{background:#14241d;padding:18px;border:1px solid #294237;border-radius:14px}a,button{color:#edf7ef;background:#20372c;border:1px solid #294237;border-radius:9px;padding:9px 12px;text-decoration:none;font:inherit;cursor:pointer}a:hover,button:hover{border-color:#7ee0a1}.muted{color:#a9c0b0}.error{color:#ff7777}.warning{color:#ffd166}.info{color:#7ee0a1}table{width:100%;border-collapse:collapse;margin-top:12px}th,td{text-align:left;vertical-align:top;padding:9px;border-bottom:1px solid #294237}th{color:#a9c0b0}code{overflow-wrap:anywhere}.actions{display:flex;gap:8px;margin:14px 0}@media(max-width:650px){table{font-size:13px}th,td{padding:6px}}</style><h1>Historico de falhas</h1><p class='muted'>Eventos recentes salvos no ESP. O registro mais antigo e substituido quando o historico circular enche.</p><div class='actions'><a href='/'>Voltar ao painel</a><button onclick='carregar()'>Atualizar</button><a href='/api/faults'>Ver JSON</a></div><section><p id='summary'>Carregando historico...</p><table><thead><tr><th>Seq.</th><th>Data/hora</th><th>Uptime</th><th>Severidade</th><th>Evento</th><th>Detalhe</th></tr></thead><tbody id='events'></tbody></table></section><script>function carregar(){fetch('/api/faults',{cache:'no-store'}).then(r=>{if(!r.ok)throw Error();return r.json()}).then(d=>{document.getElementById('summary').textContent=d.count+' eventos guardados de '+d.capacity+'; total registrado: '+d.total_recorded+'; sobrescritos: '+d.older_events_overwritten;const body=document.getElementById('events');body.replaceChildren();if(!d.events.length){const row=body.insertRow();const cell=row.insertCell();cell.colSpan=6;cell.textContent='Nenhum evento registrado.';return}d.events.slice().reverse().forEach(e=>{const row=body.insertRow();const values=[e.sequence,e.epoch?new Date(e.epoch*1000).toLocaleString('pt-BR'):'NTP sem sincronismo',Math.floor(e.uptime_seconds/86400)+'d '+Math.floor(e.uptime_seconds%86400/3600)+'h '+Math.floor(e.uptime_seconds%3600/60)+'m',e.severity.toUpperCase(),e.code,e.reset_cause?('Causa do reset: '+e.reset_cause+'; detalhe='+e.detail):('detalhe='+e.detail)];values.forEach(v=>{const c=row.insertCell();c.textContent=v});row.cells[3].className=e.severity})}).catch(()=>{document.getElementById('summary').textContent='Nao foi possivel carregar o historico.'})}carregar();setInterval(carregar,10000)</script></html>");
        html.replace("e.severity.toUpperCase()", "({error:'ERRO',warning:'ATENCAO',info:'INFO'}[e.severity]||e.severity)");
        html.replace("e.code,e.reset_cause?", "({DEVICE_BOOT:'Inicializacao',OLED_UNAVAILABLE:'OLED indisponivel',IRRIGATION_HISTORY_UNAVAILABLE:'Historico de irrigacao indisponivel',PROMETHEUS_CONFIG_UNAVAILABLE:'Configuracao Prometheus indisponivel',STATISTICS_UNAVAILABLE:'Estatisticas indisponiveis',RESERVOIR_EMPTY:'Reservatorio vazio',RESERVOIR_RESTORED:'Agua restaurada',PUMP_PULSE_LIMIT_REACHED:'Limite de pulsos atingido',WIFI_DISCONNECTED:'Wi-Fi desconectado',WIFI_RESTORED:'Wi-Fi restaurado',MQTT_DISCONNECTED:'MQTT desconectado',MQTT_RESTORED:'MQTT restaurado',SOIL_ADC_OUT_OF_RANGE:'ADC do solo fora da faixa',SOIL_ADC_RESTORED:'ADC do solo normalizado',OTA_FAILED:'Falha no OTA',IRRIGATION_HISTORY_SAVE_FAILED:'Falha ao gravar historico',STATISTICS_SAVE_FAILED:'Falha ao gravar estatisticas',SETTINGS_UNAVAILABLE:'Configuracao indisponivel'}[e.code]||e.code)+' ['+e.code+']',e.reset_cause?");
        server.sendHeader("Cache-Control", "no-store");
        server.send(200, "text/html; charset=utf-8", html);
    }

    String formatarEpoch(uint32_t epoch, const char* formato) const
    {
        if (!epoch)
            return "Sem NTP";
        time_t instante = static_cast<time_t>(epoch);
        struct tm local;
        localtime_r(&instante, &local);
        char buffer[24];
        strftime(buffer, sizeof(buffer), formato, &local);
        return String(buffer);
    }

    void responderHistoricoJson()
    {
        String json = "{\"records\":[";
        for (uint8_t i = 0; i < historico.quantidade(); ++i)
        {
            if (i) json += ",";
            const RegistroIrrigacao registro = historico.maisRecente(i);
            json += "{\"epoch\":" + String(registro.epoch) + ",\"date\":\"" +
                    formatarEpoch(registro.epoch, "%d/%m/%Y") + "\",\"time\":\"" +
                    formatarEpoch(registro.epoch, "%H:%M:%S") + "\",\"humidity\":" +
                    String(registro.umidade) + "}";
        }
        json += "]}";
        server.sendHeader("Cache-Control", "no-store");
        server.send(200, "application/json; charset=utf-8", json);
    }

    void paginaHistorico()
    {
        String html = F("<!doctype html><html lang='pt-BR'><meta charset='utf-8'><meta name='viewport' content='width=device-width,initial-scale=1'><title>Historico de irrigacao</title><style>body{font:16px system-ui;max-width:760px;margin:24px auto;padding:0 16px;background:#0b1511;color:#edf7ef}section{background:#14241d;padding:18px;border-radius:14px}table{width:100%;border-collapse:collapse}th,td{text-align:left;padding:10px;border-bottom:1px solid #294237}a{color:#7ee0a1}</style><h1>Ultimas irrigacoes</h1><p><a href='/'>Voltar ao painel</a></p><section><p>Ultimos dez ciclos concluidos; os dados ficam salvos no ESP8266 mesmo apos reinicio.</p><table><thead><tr><th>Data</th><th>Hora</th><th>Umidade</th></tr></thead><tbody id='rows'><tr><td colspan='3'>Carregando...</td></tr></tbody></table></section><script>fetch('/api/history',{cache:'no-store'}).then(r=>r.json()).then(d=>{const e=document.getElementById('rows');e.innerHTML=d.records.length?d.records.map(x=>'<tr><td>'+x.date+'</td><td>'+x.time+'</td><td>'+x.humidity+'%</td></tr>').join(''):'<tr><td colspan=\"3\">Nenhuma irrigacao registrada</td></tr>'}).catch(()=>document.getElementById('rows').innerHTML='<tr><td colspan=\"3\">Historico indisponivel</td></tr>');</script></html>");
        server.send(200, "text/html; charset=utf-8", html);
    }

    String paginaRedes()
    {
        String html = F("<!doctype html><html lang='pt-BR'><meta charset='utf-8'><meta name='viewport' content='width=device-width,initial-scale=1'><title>Configurar irrigador</title><style>body{font:16px system-ui;max-width:760px;margin:24px auto;padding:0 16px;background:#0b1511;color:#edf7ef}section{background:#14241d;padding:18px;border-radius:14px;margin:14px 0}input{box-sizing:border-box;width:100%;padding:10px;margin:5px 0 12px;background:#0c1812;color:white;border:1px solid #294237;border-radius:8px}button,a{padding:10px 14px;border-radius:8px;background:#20372c;color:white;border:1px solid #294237;text-decoration:none}label{display:block;color:#a9c0b0}.grid{display:grid;grid-template-columns:1fr 1fr;gap:12px}@media(max-width:600px){.grid{grid-template-columns:1fr}}</style><h1>Wi-Fi e relogio</h1><p><a href='/'>Painel</a> <a href='/homeassistant'>Home Assistant</a> <a href='/prometheus'>Prometheus</a></p><section><h2>Redes Wi-Fi salvas</h2><p>Cadastre ate cinco redes. SSID vazio remove a posicao; senha vazia mantem a senha atual quando o SSID nao mudar.</p><form method='post' action='/salvar'>");
        for (uint8_t i = 0; i < 5; ++i)
        {
            html += "<fieldset><legend>Rede " + String(i + 1) + "</legend><label>SSID<input maxlength='32' name='ssid" +
                    String(i) + "' value='" + escaparHtml(settings.dados.ssid[i]) + "'></label><label>Senha Wi-Fi<input type='password' maxlength='64' name='pass" +
                    String(i) + "' autocomplete='new-password' placeholder='Deixe vazio para manter'></label></fieldset>";
        }
        html += F("<p><button type='submit'>Salvar redes e reiniciar</button></p></form></section><section><h2>Fuso e horario</h2><form method='post' action='/set_fuso'><label>Fuso UTC (horas inteiras)<input type='number' name='fuso' min='-12' max='14' value='");
        html += String(settings.dados.fuso);
        html += F("' required></label><label><input style='width:auto' type='checkbox' name='dst' value='1'");
        if (settings.dados.horarioVerao) html += F(" checked");
        html += F("> Aplicar +1 hora de horario de verao</label><p><button type='submit'>Salvar fuso</button> <button type='button' onclick=\"fetch('/ntp_sync',{method:'POST'}).then(r=>r.text()).then(alert)\">Sincronizar NTP</button></p></form><p>Hora atual: ");
        html += dataTexto() + " " + horaTexto();
        html += F(". Requer Wi-Fi com acesso a Internet; servidores a.st1.ntp.br, pool.ntp.org e time.nist.gov.</p></section><p><a href='/'>Voltar ao painel</a></p></html>");
        return html;
    }

    void salvarRedes()
    {
        IrrigadorPersistencia proxima = settings.dados;
        for (uint8_t i = 0; i < 5; ++i)
        {
            const String sufixo = String(i);
            String ssid = server.arg("ssid" + sufixo);
            String senha = server.arg("pass" + sufixo);
            ssid.trim();
            if (ssid.length() > 32 || senha.length() > 64)
            {
                server.send(400, "text/plain; charset=utf-8", "SSID ou senha acima do limite.");
                return;
            }
            if (!ssid.length())
            {
                memset(proxima.ssid[i], 0, sizeof(proxima.ssid[i]));
                memset(proxima.senhaWifi[i], 0, sizeof(proxima.senhaWifi[i]));
            }
            else
            {
                if (!senha.length() && ssid == settings.dados.ssid[i])
                    senha = settings.dados.senhaWifi[i];
                ssid.toCharArray(proxima.ssid[i], sizeof(proxima.ssid[i]));
                senha.toCharArray(proxima.senhaWifi[i], sizeof(proxima.senhaWifi[i]));
            }
        }
        settings.dados = proxima;
        if (!settings.save())
        {
            server.send(500, "text/plain; charset=utf-8", "Falha ao gravar configuracao na EEPROM.");
            return;
        }
        server.send(200, "text/html; charset=utf-8", "<meta charset='utf-8'><h2>Redes salvas</h2><p>O irrigador vai reiniciar. Reconecte-se a rede configurada.</p>");
        agendarReinicio(1200);
    }

    void salvarFuso()
    {
        long fuso;
        if (!parseInteiro(server.arg("fuso"), -12, 14, fuso))
        {
            server.send(400, "text/plain; charset=utf-8", "Use um fuso inteiro entre -12 e 14.");
            return;
        }
        settings.dados.fuso = static_cast<int8_t>(fuso);
        settings.dados.horarioVerao = server.hasArg("dst") ? 1 : 0;
        if (!settings.save())
        {
            server.send(500, "text/plain; charset=utf-8", "Falha ao gravar o fuso.");
            return;
        }
        if (WiFi.status() == WL_CONNECTED)
            configurarRelogio();
        server.sendHeader("Location", "/config");
        server.send(303, "text/plain; charset=utf-8", "Fuso salvo.");
    }

    void paginaHomeAssistant()
    {
        const auto& cfg = settings.dados;
        String html = F("<!doctype html><html lang='pt-BR'><meta charset='utf-8'><meta name='viewport' content='width=device-width,initial-scale=1'><title>Home Assistant</title><style>body{font:16px system-ui;max-width:680px;margin:24px auto;padding:0 16px;background:#0b1511;color:#edf7ef}section{background:#14241d;padding:18px;border-radius:14px}input{box-sizing:border-box;width:100%;padding:10px;margin:5px 0 12px;background:#0c1812;color:white;border:1px solid #294237;border-radius:8px}label{display:block;color:#a9c0b0}button,a{padding:10px 14px;border-radius:8px;background:#20372c;color:white;border:1px solid #294237;text-decoration:none}</style><h1>Home Assistant / MQTT</h1><p><a href='/'>Painel</a> <a href='/config'>Wi-Fi e relogio</a> <a href='/prometheus'>Prometheus</a></p><section><p>Broker MQTT do Home Assistant. As entidades deste projeto sao sensores do irrigador; a bomba continua sob controle automatico local.</p><form method='post' action='/homeassistant'><label><input style='width:auto' type='checkbox' name='enabled' value='1'");
        if (cfg.mqttHabilitado) html += F(" checked");
        html += F("> Habilitar MQTT Discovery</label><label>Endereco ou IP do broker<input name='host' maxlength='95' value='");
        html += escaparHtml(cfg.hostMqtt);
        html += F("'></label><label>Porta<input type='number' min='1' max='65535' name='port' value='");
        html += String(cfg.portaMqtt);
        html += F("'></label><label>Usuario (opcional)<input name='user' maxlength='31' value='");
        html += escaparHtml(cfg.usuarioMqtt);
        html += F("'></label><label>Senha<input type='password' name='password' maxlength='63' autocomplete='new-password' placeholder='");
        html += cfg.senhaMqtt[0] ? "Senha salva; vazio mantem" : "Opcional";
        html += F("'></label><label>Intervalo de publicacao (segundos)<input type='number' min='5' max='3600' name='interval' value='");
        html += String(cfg.intervaloMqtt);
        html += F("'></label><label><input style='width:auto' type='checkbox' name='clear_password' value='1'> Apagar senha salva</label><button type='submit'>Salvar configuracao</button></form><p>Estado MQTT: ");
        html += ha.status();
        html += F("</p><p>Entidades: umidade do solo, ADC, reservatorio Cheio/Vazio, bomba, falha de irrigacao e botao para sincronizar NTP.</p></section></html>");
        server.send(200, "text/html; charset=utf-8", html);
    }

    void salvarHomeAssistant()
    {
        String host = server.arg("host");
        String user = server.arg("user");
        String password = server.arg("password");
        host.trim(); user.trim();
        long port, interval;
        const bool enabled = server.hasArg("enabled");
        if ((enabled && host.length() == 0) || host.length() > 95 || user.length() > 31 || password.length() > 63 ||
            !parseInteiro(server.arg("port"), 1, 65535, port) ||
            !parseInteiro(server.arg("interval"), 5, 3600, interval) ||
            (host.length() && !hostValido(host)))
        {
            server.send(400, "text/plain; charset=utf-8", "Confira host, credenciais, porta e intervalo MQTT.");
            return;
        }
        IrrigadorPersistencia proxima = settings.dados;
        proxima.mqttHabilitado = enabled ? 1 : 0;
        proxima.portaMqtt = static_cast<uint16_t>(port);
        proxima.intervaloMqtt = static_cast<uint16_t>(interval);
        host.toCharArray(proxima.hostMqtt, sizeof(proxima.hostMqtt));
        user.toCharArray(proxima.usuarioMqtt, sizeof(proxima.usuarioMqtt));
        if (server.hasArg("clear_password"))
            memset(proxima.senhaMqtt, 0, sizeof(proxima.senhaMqtt));
        else if (password.length())
            password.toCharArray(proxima.senhaMqtt, sizeof(proxima.senhaMqtt));
        settings.dados = proxima;
        if (!settings.save())
        {
            server.send(500, "text/plain; charset=utf-8", "Falha ao salvar configuracao MQTT.");
            return;
        }
        ha.configurationChanged();
        server.sendHeader("Location", "/homeassistant");
        server.send(303, "text/plain; charset=utf-8", "Configuracao MQTT salva.");
    }

    static bool hostValido(const String& host)
    {
        if (!host.length()) return false;
        for (size_t i = 0; i < host.length(); ++i)
        {
            const char c = host[i];
            if (!(isalnum(static_cast<unsigned char>(c)) || c == '.' || c == '-'))
                return false;
        }
        return true;
    }

    void paginaPrometheus()
    {
        String html = F("<!doctype html><html lang='pt-BR'><meta charset='utf-8'><meta name='viewport' content='width=device-width,initial-scale=1'><title>Prometheus</title><style>body{font:16px system-ui;max-width:760px;margin:24px auto;padding:0 16px;background:#0b1511;color:#edf7ef}section{background:#14241d;padding:18px;border-radius:14px;margin:14px 0}input,textarea{box-sizing:border-box;width:100%;padding:10px;margin:6px 0 12px;background:#0c1812;color:white;border:1px solid #294237;border-radius:8px}label{display:block;color:#a9c0b0}.row{display:grid;grid-template-columns:1fr 1fr;gap:12px}button,a{padding:10px 14px;border-radius:8px;background:#20372c;color:white;border:1px solid #294237;text-decoration:none}textarea{min-height:150px;font-family:monospace}@media(max-width:600px){.row{grid-template-columns:1fr}}</style><h1>Prometheus</h1><p><a href='/'>Painel</a> <a href='/config'>Wi-Fi e relogio</a> <a href='/homeassistant'>Home Assistant</a></p><section><h2>Servidor e coleta</h2><form method='post' action='/prometheus'><label>Endereco do servidor Prometheus (IP ou DNS)<input name='host' maxlength='95' placeholder='192.168.1.10 ou prometheus.local' value='");
        html += escaparHtml(prometheus.dados.hostServidor);
        html += F("' autocomplete='off' required></label><div class='row'><label>Porta de metricas deste ESP8266<input type='number' min='1' max='65535' name='port' value='");
        html += String(prometheus.dados.portaMetricas);
        html += F("' required></label><label>Intervalo de coleta (segundos)<input type='number' min='5' max='3600' name='interval' value='");
        html += String(prometheus.dados.intervalo);
        html += F("' required></label></div><label><input style='width:auto' type='checkbox' name='enabled' value='1'");
        if (prometheus.dados.habilitado) html += F(" checked");
        html += F("> Habilitar endpoint /metrics</label><button type='submit'>Salvar preferências</button></form><p>Porta web e painel: 80. Porta de métricas atualmente ativa: ");
        html += String(activeMetricsPort);
        html += F(". Uma porta de métricas diferente de 80 atende somente /metrics.</p></section><section><h2>Ativar no servidor Prometheus</h2><p>Copie o job abaixo para a seção scrape_configs do servidor e recarregue a configuração. Salvar aqui não altera o servidor Prometheus automaticamente.</p><textarea readonly>");
        html += configPrometheus();
        html += F("</textarea><p><a href='/prometheus.yml'>Baixar prometheus.yml</a> &nbsp; <a id='metrics-link' href='/metrics'>Ver /metrics</a></p><p>O campo de endereço identifica o servidor Prometheus. O alvo YAML usa o IP atual deste irrigador; reserve esse IP no roteador. O YAML inclui a chave scrape_configs; em um arquivo existente, copie somente o item do job para a lista, sem duplicar essa chave.</p></section><script>const metricsUrl=new URL('/metrics',window.location.href);metricsUrl.port='");
        html += String(prometheus.dados.portaMetricas);
        html += F("';document.getElementById('metrics-link').href=metricsUrl.href;</script></html>");
        server.send(200, "text/html; charset=utf-8", html);
    }

    void salvarPrometheus()
    {
        salvarPreferenciasPrometheus(false);
    }

    void responderConfigPrometheus()
    {
        String json = "{\"host\":\"" + escaparJson(prometheus.dados.hostServidor) +
                      "\",\"port\":" + String(prometheus.dados.portaMetricas) +
                      ",\"interval\":" + String(prometheus.dados.intervalo) +
                      ",\"enabled\":" + String(prometheus.dados.habilitado ? "true" : "false") +
                      ",\"active_port\":" + String(activeMetricsPort) +
                      ",\"web_port\":80,\"mode\":\"pull\",\"scrape_config\":\"" +
                      escaparJson(configPrometheus()) + "\"}";
        server.send(200, "application/json; charset=utf-8", json);
    }

    void salvarConfigPrometheusApi()
    {
        salvarPreferenciasPrometheus(true);
    }

    void salvarPreferenciasPrometheus(bool api)
    {
        String host = server.arg("host");
        host.trim();
        long porta, intervalo;
        const bool habilitado = api && !server.hasArg("enabled")
                                    ? prometheus.dados.habilitado != 0
                                    : server.hasArg("enabled");
        if (host.length() > sizeof(prometheus.dados.hostServidor) - 1 ||
            (host.length() && !hostValido(host)) ||
            (habilitado && host.length() == 0) ||
            !parseInteiro(server.arg("port"), 1, 65535, porta) ||
            porta == 8266 ||
            !parseInteiro(server.arg("interval"), 5, 3600, intervalo))
        {
            server.send(400, "text/plain; charset=utf-8", "Confira host, porta e intervalo Prometheus.");
            return;
        }

        PrometheusPersistencia anterior = prometheus.dados;
        host.toCharArray(prometheus.dados.hostServidor, sizeof(prometheus.dados.hostServidor));
        prometheus.dados.portaMetricas = static_cast<uint16_t>(porta);
        prometheus.dados.intervalo = static_cast<uint16_t>(intervalo);
        prometheus.dados.habilitado = habilitado ? 1 : 0;
        if (!prometheus.salvar())
        {
            prometheus.dados = anterior;
            server.send(503, "text/plain; charset=utf-8", "Falha ao persistir configuracao Prometheus.");
            return;
        }

        portaMetricasPendente = true;
        instanteSalvarPortaMetricas = millis();
        if (api)
            responderConfigPrometheus();
        else
        {
            server.sendHeader("Location", "/prometheus");
            server.send(303, "text/plain; charset=utf-8", "Preferencias salvas; porta de metricas sera aplicada.");
        }
    }

    void aplicarPortaMetricas()
    {
        portaMetricasPendente = false;
        metricsServer.reset();
        activeMetricsPort = prometheus.dados.portaMetricas;
        if (activeMetricsPort == 80)
        {
            Serial.println(F("[PROM] Coleta /metrics ativa na porta web 80."));
            return;
        }
        metricsServer.reset(new ESP8266WebServer(activeMetricsPort));
        metricsServer->on("/metrics", HTTP_GET, [this]() { responderMetricas(*metricsServer); });
        metricsServer->begin();
        Serial.printf("[PROM] Coleta /metrics ativa na porta %u; painel continua na 80.\n", activeMetricsPort);
    }

    String configPrometheus() const
    {
        const String ip = WiFi.status() == WL_CONNECTED ? WiFi.localIP().toString() : WiFi.softAPIP().toString();
        return "# Adicione este job em scrape_configs no servidor Prometheus.\n"
               "scrape_configs:\n  - job_name: 'irrigador'\n    scrape_interval: " +
               String(prometheus.dados.intervalo) +
               "s\n    metrics_path: /metrics\n    static_configs:\n      - targets: ['" + ip + ":" +
               String(prometheus.dados.portaMetricas) + "']\n";
    }

    void baixarConfigPrometheus()
    {
        server.sendHeader("Content-Disposition", "attachment; filename=prometheus-irrigador.yml");
        server.send(200, "text/yaml; charset=utf-8", configPrometheus());
    }
    void paginaOtaIde()
    {
        String html = F("<!doctype html><html lang='pt-BR'><meta charset='utf-8'><meta name='viewport' content='width=device-width,initial-scale=1'><title>OTA pela Arduino IDE</title><style>body{font:16px system-ui;max-width:700px;margin:24px auto;padding:0 16px;background:#0b1511;color:#edf7ef}section{background:#14241d;padding:18px;border-radius:14px}a{color:#7ee0a1}</style><h1>Atualizacao OTA pela Arduino IDE</h1><section><ol><li>Conecte o ESP8266 e o computador a mesma rede Wi-Fi.</li><li>Na Arduino IDE, selecione a placa ESP8266 usada neste projeto.</li><li>Em Ferramentas &gt; Porta, selecione a porta de rede anunciada como Irrigador.</li><li>Use Carregar para enviar o firmware. O OTA nao solicita senha.</li></ol><p>A primeira gravacao e a recuperacao de falha devem ser feitas por USB. A opcao OTA depende de configuracao de flash com espaco para imagem OTA e suporte mDNS na rede.</p><p>Este projeto nao oferece upload de firmware pelo navegador. Qualquer dispositivo com acesso a rede local pode tentar atualizar o firmware; use somente em rede confiavel.</p></section><p><a href='/'>Voltar ao painel</a></p></html>");
        server.send(200, "text/html; charset=utf-8", html);
    }

    void responderMetricas(ESP8266WebServer& destino)
    {
        if (!prometheus.dados.habilitado)
        {
            destino.send(404, "text/plain; version=0.0.4", "# endpoint disabled\n");
            return;
        }
        String m;
        m.reserve(5000);
        m += "# HELP irrigador_soil_moisture_percent Umidade relativa calculada do solo.\n# TYPE irrigador_soil_moisture_percent gauge\nirrigador_soil_moisture_percent ";
        m += String(estadoUmidade);
        m += "\n# HELP irrigador_soil_adc Leitura ADC do sensor de solo.\n# TYPE irrigador_soil_adc gauge\nirrigador_soil_adc ";
        m += String(estadoAdc);
        m += "\n# HELP irrigador_tank_water Agua detectada no reservatorio (1=sim).\n# TYPE irrigador_tank_water gauge\nirrigador_tank_water ";
        m += aguaPresente ? "1" : "0";
        m += "\n# HELP irrigador_pump_running Bomba ligada (1=sim).\n# TYPE irrigador_pump_running gauge\nirrigador_pump_running ";
        m += bombaLigada ? "1" : "0";
        m += "\n# HELP irrigador_irrigation_fault Falha travada por limite de pulsos.\n# TYPE irrigador_irrigation_fault gauge\nirrigador_irrigation_fault ";
        m += falhaIrrigacao ? "1" : "0";
        m += "\n# HELP irrigador_pump_pulses Pulsos usados no ciclo atual.\n# TYPE irrigador_pump_pulses gauge\nirrigador_pump_pulses ";
        m += String(pulsosCiclo);
        m += "\n# HELP irrigador_wifi_connected Wi-Fi conectado (1=sim).\n# TYPE irrigador_wifi_connected gauge\nirrigador_wifi_connected ";
        m += WiFi.status() == WL_CONNECTED ? "1\n" : "0\n";
        m += "# HELP irrigador_wifi_rssi_dbm Nivel do sinal Wi-Fi em dBm (0 quando desconectado).\n# TYPE irrigador_wifi_rssi_dbm gauge\nirrigador_wifi_rssi_dbm ";
        m += String(rssiAtual()) + "\n";
        m += "# HELP irrigador_ntp_synced Relogio sincronizado por NTP (1=sim).\n# TYPE irrigador_ntp_synced gauge\nirrigador_ntp_synced ";
        m += ntpValido() ? "1\n" : "0\n";
        m += "# HELP irrigador_mqtt_connected Broker MQTT conectado (1=sim).\n# TYPE irrigador_mqtt_connected gauge\nirrigador_mqtt_connected ";
        m += statusMqtt() == "Conectado" ? "1\n" : "0\n";
        m += "# HELP irrigador_uptime_seconds Tempo desde a inicializacao em segundos.\n# TYPE irrigador_uptime_seconds gauge\nirrigador_uptime_seconds ";
        m += String(millis() / 1000UL) + "\n";
        m += "# HELP irrigador_moisture_start_threshold_percent Umidade abaixo da qual inicia a irrigacao.\n# TYPE irrigador_moisture_start_threshold_percent gauge\nirrigador_moisture_start_threshold_percent ";
        m += String(Config::UMIDADE_BOMBA_LIGA) + "\n";
        m += "# HELP irrigador_moisture_stop_threshold_percent Umidade a partir da qual encerra a irrigacao.\n# TYPE irrigador_moisture_stop_threshold_percent gauge\nirrigador_moisture_stop_threshold_percent ";
        m += String(Config::UMIDADE_BOMBA_DESLIGA) + "\n";
        m += "# HELP irrigador_pump_pulse_duration_seconds Duracao configurada de cada pulso da bomba.\n# TYPE irrigador_pump_pulse_duration_seconds gauge\nirrigador_pump_pulse_duration_seconds ";
        m += String(static_cast<double>(Config::DURACAO_PULSO_BOMBA_MS) / 1000.0, 3) + "\n";
        m += "# HELP irrigador_pump_pause_duration_seconds Pausa configurada entre pulsos da bomba.\n# TYPE irrigador_pump_pause_duration_seconds gauge\nirrigador_pump_pause_duration_seconds ";
        m += String(static_cast<double>(Config::TEMPO_ABSORCAO_BOMBA_MS) / 1000.0, 3) + "\n";
        m += "# HELP irrigador_pump_cycle_pulse_limit Limite de pulsos por ciclo de irrigacao.\n# TYPE irrigador_pump_cycle_pulse_limit gauge\nirrigador_pump_cycle_pulse_limit ";
        m += String(Config::MAX_PULSOS_BOMBA_POR_CICLO) + "\n";
        const DadosEstatisticasIrrigacao& s = estatisticas.dados;
        m += "# HELP irrigador_cycles_started Ciclos de irrigacao iniciados desde o ultimo reset UDP.\n# TYPE irrigador_cycles_started gauge\nirrigador_cycles_started ";
        m += String(s.ciclosIniciados);
        m += "\n# HELP irrigador_cycles_completed Ciclos de irrigacao concluidos desde o ultimo reset UDP.\n# TYPE irrigador_cycles_completed gauge\nirrigador_cycles_completed ";
        m += String(s.ciclosConcluidos);
        m += "\n# HELP irrigador_pump_activations Acionamentos da bomba desde o ultimo reset UDP.\n# TYPE irrigador_pump_activations gauge\nirrigador_pump_activations ";
        m += String(s.acionamentosBomba);
        m += "\n# HELP irrigador_pump_runtime_seconds Tempo acumulado da bomba em segundos desde o ultimo reset UDP.\n# TYPE irrigador_pump_runtime_seconds gauge\nirrigador_pump_runtime_seconds ";
        m += String(static_cast<double>(estatisticas.tempoBombaTotalMs()) / 1000.0, 3);
        m += "\n# HELP irrigador_reservoir_empty_events Transicoes do reservatorio para vazio desde o ultimo reset UDP.\n# TYPE irrigador_reservoir_empty_events gauge\nirrigador_reservoir_empty_events ";
        m += String(s.eventosReservatorioVazio);
        m += "\n# HELP irrigador_irrigation_limit_faults Falhas por limite de irrigacao desde o ultimo reset UDP.\n# TYPE irrigador_irrigation_limit_faults gauge\nirrigador_irrigation_limit_faults ";
        m += String(s.falhasLimite);
        m += "\n";
        m += falhas.metricasPrometheus();
        destino.sendHeader("Cache-Control", "no-store");
        destino.send(200, "text/plain; version=0.0.4; charset=utf-8", m);
    }
    void comandoWeb()
    {
        String cmd = server.arg("command");
        cmd.trim(); cmd.toLowerCase();
        if (cmd == "help" || cmd == "status" || cmd == "info" || cmd == "time" || cmd == "date" ||
            cmd == "ntp_status" || cmd == "net_info" || cmd == "ip" || cmd == "rssi" ||
            cmd == "soil" || cmd == "tank" || cmd == "pump_status" || cmd == "stats" ||
            cmd == "ntp_sync" || cmd == "history" || cmd == "faults")
        {
            server.send(200, "text/plain; charset=utf-8", executarComando(cmd));
        }
        else
            server.send(403, "text/plain; charset=utf-8", "Comando nao permitido pela web. Use a serial para comandos administrativos.");
    }

    String executarComando(String cmd)
    {
        cmd.trim(); cmd.toLowerCase();
        if (cmd == "help")
            return F("HELP\nSTATUS\nINFO\nTIME\nDATE\nNTP_SYNC\nNTP_STATUS\nSET_FUSO:-3\nDST_ON\nDST_OFF\nIP\nRSSI\nNET_INFO\nSOIL\nTANK\nPUMP_STATUS\nSTATS\nHISTORY\nFAULTS\nREBOOT\nRESET_WIFI\nRESET_STATS (somente UDP)\n");
        if (cmd == "time") return "Hora: " + horaTexto() + "\n";
        if (cmd == "date") return "Data: " + dataTexto() + "\n";
        if (cmd == "ntp_sync")
        {
            if (WiFi.status() != WL_CONNECTED) return "NTP: sem Wi-Fi.\n";
            configurarRelogio(); return "NTP: sincronizacao solicitada.\n";
        }
        if (cmd == "ntp_status") return "NTP: " + String(horaValida() ? "OK" : (WiFi.status() == WL_CONNECTED ? "AGUARDANDO" : "SEM WIFI")) + "\nData: " + dataTexto() + "\nHora: " + horaTexto() + "\n";
        if (cmd == "ip") return "IP: " + (WiFi.status() == WL_CONNECTED ? WiFi.localIP().toString() : WiFi.softAPIP().toString()) + "\n";
        if (cmd == "rssi") return WiFi.status() == WL_CONNECTED ? "RSSI: " + String(WiFi.RSSI()) + " dBm\n" : "RSSI: sem conexao\n";
        if (cmd == "net_info") return "SSID: " + WiFi.SSID() + "\nIP: " + (WiFi.status() == WL_CONNECTED ? WiFi.localIP().toString() : WiFi.softAPIP().toString()) + "\nRSSI: " + String(WiFi.status() == WL_CONNECTED ? WiFi.RSSI() : 0) + " dBm\nPortal: " + String(Config::NOME_PORTAL) + "\n";
        if (cmd == "soil") return "ADC: " + String(estadoAdc) + "\nUmidade: " + String(estadoUmidade) + "%\n";
        if (cmd == "tank") return String("Reservatorio: ") + (aguaPresente ? "AGUA DETECTADA\n" : "SEM AGUA\n");
        if (cmd == "pump_status") return String("Bomba: ") + (bombaLigada ? "LIGADA\n" : "DESLIGADA\n") + "Pulsos: " + String(pulsosCiclo) + "/" + String(Config::MAX_PULSOS_BOMBA_POR_CICLO) + "\nFalha: " + (falhaIrrigacao ? "SIM\n" : "NAO\n");
        if (cmd == "stats") return estatisticas.json() + "\n";
        if (cmd == "history") return textoHistorico();
        if (cmd == "faults") return falhas.json() + "\n";
        if (cmd == "status" || cmd == "info") return "Wi-Fi: " + String(WiFi.status() == WL_CONNECTED ? "CONECTADO" : "PORTAL/DESCONECTADO") + "\n" + "Rede: " + WiFi.SSID() + "\n" + "IP: " + (WiFi.status() == WL_CONNECTED ? WiFi.localIP().toString() : WiFi.softAPIP().toString()) + "\nNTP: " + (horaValida() ? "OK" : "AGUARDANDO") + "\n" + "Umidade: " + String(estadoUmidade) + "%\n" + "Reservatorio: " + (aguaPresente ? "OK" : "SEM AGUA") + "\nBomba: " + (bombaLigada ? "LIGADA" : "DESLIGADA") + "\nMQTT: " + ha.status() + "\nUptime: " + String(millis() / 1000) + " s\n";
        if (cmd == "set_fuso" || cmd.startsWith("set_fuso:"))
        {
            const int separador = cmd.indexOf(':'); long fuso;
            if (separador < 0 || !parseInteiro(cmd.substring(separador + 1), -12, 14, fuso)) return "Uso: SET_FUSO:-3 (inteiro de -12 a 14)\n";
            settings.dados.fuso = static_cast<int8_t>(fuso);
            if (!settings.save()) return "Falha ao salvar fuso.\n";
            if (WiFi.status() == WL_CONNECTED) configurarRelogio();
            return "Fuso UTC atualizado: " + String(fuso) + "\n";
        }
        if (cmd == "dst_on" || cmd == "dst_off")
        {
            settings.dados.horarioVerao = cmd == "dst_on" ? 1 : 0;
            if (!settings.save()) return "Falha ao salvar horario de verao.\n";
            if (WiFi.status() == WL_CONNECTED) configurarRelogio();
            return String("Horario de verao: ") + (settings.dados.horarioVerao ? "ATIVADO\n" : "DESATIVADO\n");
        }
        if (cmd == "reboot") { agendarReinicio(500); return "Reinicializacao agendada.\n"; }
        if (cmd == "reset_wifi") { settings.clearNetworks(); agendarReinicio(500); return "Redes apagadas; iniciando portal apos reinicio.\n"; }
        return "Comando desconhecido. Envie HELP.\n";
    }

    String textoHistorico() const
    {
        if (!historico.quantidade())
            return "Nenhuma irrigacao concluida registrada.\n";
        String resposta = "Ultimas irrigacoes (mais recente primeiro):\n";
        for (uint8_t i = 0; i < historico.quantidade(); ++i)
        {
            const RegistroIrrigacao registro = historico.maisRecente(i);
            resposta += String(i + 1) + ") " + formatarEpoch(registro.epoch, "%d/%m/%Y") + " " +
                        formatarEpoch(registro.epoch, "%H:%M:%S") + " umidade=" +
                        String(registro.umidade) + "%\n";
        }
        return resposta;
    }

    void processarSerial()
    {
        for (uint8_t lidos = 0; lidos < 64 && Serial.available(); ++lidos)
        {
            const char c = static_cast<char>(Serial.read());
            if (c == '\r') continue;
            if (c == '\n')
            {
                if (descartarLinha) Serial.println(F("Erro: limite de 255 caracteres ASCII por linha."));
                else if (linhaSerial.length()) Serial.print(executarComando(linhaSerial));
                linhaSerial = ""; descartarLinha = false;
            }
            else if (!descartarLinha)
            {
                if (c < 32 || c > 126 || linhaSerial.length() >= 255) { linhaSerial = ""; descartarLinha = true; }
                else linhaSerial += c;
            }
        }
    }

    void processarUdp()
    {
        const int tamanho = udp.parsePacket();
        if (tamanho <= 0) return;
        const IPAddress origem = udp.remoteIP();
        const uint16_t porta = udp.remotePort();
        char buffer[256];
        const int lidos = udp.read(buffer, sizeof(buffer) - 1);
        udp.flush();
        if (lidos <= 0) return;
        buffer[lidos] = '\0';
        String comando(buffer);
        comando.trim();
        String normalizado = comando;
        normalizado.toLowerCase();
        String resposta;
        if (normalizado == "reset_stats")
            resposta = estatisticas.zerar(bombaLigada) ? "Estatisticas zeradas.\n" :
                                              "Falha ao zerar estatisticas na EEPROM.\n";
        else
            resposta = executarComando(comando);
        udp.beginPacket(origem, porta); udp.print(resposta); udp.endPacket();
    }

    void agendarReinicio(uint32_t atraso)
    {
        reiniciarEm = millis() + atraso;
        reinicioAgendado = true;
    }
};

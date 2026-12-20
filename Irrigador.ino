#include "config.h"
#include "SensorSolo.h"
#include "SensorNivelAgua.h"
#include "Irrigador.h"
#include "DisplayOLED.h"
#include "IrrigadorSettings.h"
#include "HistoricoIrrigacao.h"
#include "PrometheusSettings.h"
#include "EstatisticasIrrigacao.h"
#include "HistoricoFalhas.h"
#include "HomeAssistantIrrigador.h"
#include "IrrigadorWeb.h"

SensorSolo sensor;
SensorNivelAgua sensorNivelAgua;
Irrigador irrigador(sensor);
DisplayOLED oled;
IrrigadorSettings armazenamento;
HistoricoIrrigacao historico;
PrometheusSettings prometheusSettings;
EstatisticasIrrigacao estatisticas;
HistoricoFalhas historicoFalhas;
HomeAssistantIrrigador homeAssistant(armazenamento);
IrrigadorWeb web(armazenamento, homeAssistant, historico, prometheusSettings, estatisticas,
                 historicoFalhas, oled);
bool otaEmAndamento = false;
bool oledDisponivel = false;

bool botaoAnterior = HIGH;
bool botaoEstavel = HIGH;
uint32_t instanteMudancaBotao = 0;
uint32_t instanteUltimoBeep = 0;
bool primeiroBeepPendente = false;
bool bombaLigada = false;
bool cicloIrrigacaoSolicitado = false;
bool falhaLimiteIrrigacao = false;
uint8_t pulsosBombaNoCiclo = 0;
uint32_t instanteFaseBomba = 0;

enum class FaseBomba
{
    INATIVA,
    PULSO,
    ABSORCAO,
    AGUARDANDO_AGUA,
    FALHA_LIMITE
};

enum class TipoAvisoBuzzer
{
    SILENCIO,
    SOLO_SECO,
    SEM_AGUA
};

FaseBomba faseBomba = FaseBomba::INATIVA;
TipoAvisoBuzzer tipoAvisoBuzzer = TipoAvisoBuzzer::SILENCIO;

int16_t classificarMotivoReset(const String& motivo)
{
    if (motivo.indexOf("Power") >= 0) return 1;
    if (motivo.indexOf("Software Watchdog") >= 0) return 7;
    if (motivo.indexOf("Hardware Watchdog") >= 0 || motivo.indexOf("Watchdog") >= 0) return 2;
    if (motivo.indexOf("Exception") >= 0) return 3;
    if (motivo.indexOf("Software") >= 0 || motivo.indexOf("restart") >= 0) return 4;
    if (motivo.indexOf("Deep-Sleep") >= 0) return 5;
    if (motivo.indexOf("External") >= 0) return 6;
    return 0;
}

bool monitorRedeInicializado = false;
bool monitorRedeEstavel = false;
bool monitorRedeCandidato = false;
bool monitorRedeJaConectou = false;
uint32_t monitorRedeDesde = 0;
bool monitorMqttInicializado = false;
bool monitorMqttEstavel = false;
bool monitorMqttCandidato = false;
bool monitorMqttJaConectou = false;
uint32_t monitorMqttDesde = 0;

void monitorarConectividade(bool conectado, bool& inicializado, bool& estavel,
                            bool& candidato, bool& jaConectou, uint32_t& desde,
                            CodigoFalhaIrrigador desconectado,
                            CodigoFalhaIrrigador restaurado)
{
    const uint32_t agora = millis();
    if (!inicializado)
    {
        inicializado = true;
        estavel = conectado;
        candidato = conectado;
        jaConectou = conectado;
        desde = agora;
        return;
    }
    if (conectado != candidato)
    {
        candidato = conectado;
        desde = agora;
        return;
    }
    if (candidato == estavel || (agora - desde) < 5000UL)
        return;
    if (!candidato && jaConectou)
        web.registrarEventoFalha(desconectado);
    else if (candidato && jaConectou)
        web.registrarEventoFalha(restaurado);
    estavel = candidato;
    if (estavel)
        jaConectou = true;
}

void definirBomba(bool ligar, const char* mensagem)
{
    if (ligar == bombaLigada)
        return;

    bombaLigada = ligar;
    if (bombaLigada)
    {
        if (!web.estatisticasIrrigacao().registrarBombaLigada())
            web.registrarEventoFalha(CodigoFalhaIrrigador::ESTATISTICAS_GRAVACAO_FALHOU);
    }
    else
    {
        if (!web.estatisticasIrrigacao().registrarBombaDesligada())
            web.registrarEventoFalha(CodigoFalhaIrrigador::ESTATISTICAS_GRAVACAO_FALHOU);
    }
    digitalWrite(Config::PIN_RELE_BOMBA,
                 bombaLigada ? Config::RELE_BOMBA_LIGADO : Config::RELE_BOMBA_DESLIGADO);
    Serial.println(mensagem);
}

void atualizarBomba(int umidade, bool aguaDisponivel)
{
    const uint32_t agora = millis();

    if (otaEmAndamento)
    {
        cicloIrrigacaoSolicitado = false;
        faseBomba = FaseBomba::INATIVA;
        definirBomba(false, "Bomba DESLIGADA - atualizacao OTA");
        return;
    }

    if (!falhaLimiteIrrigacao && !cicloIrrigacaoSolicitado &&
        umidade < Config::UMIDADE_BOMBA_LIGA)
    {
        cicloIrrigacaoSolicitado = true;
        pulsosBombaNoCiclo = 0;
        faseBomba = FaseBomba::INATIVA;
        if (!web.estatisticasIrrigacao().registrarCicloIniciado())
            web.registrarEventoFalha(CodigoFalhaIrrigador::ESTATISTICAS_GRAVACAO_FALHOU);
        Serial.println("Ciclo de irrigacao iniciado");
    }

    if (cicloIrrigacaoSolicitado && umidade >= Config::UMIDADE_BOMBA_DESLIGA)
    {
        cicloIrrigacaoSolicitado = false;
        faseBomba = FaseBomba::INATIVA;
        definirBomba(false, "Bomba DESLIGADA - umidade desejada atingida");
        Serial.println("Ciclo de irrigacao concluido");
        if (pulsosBombaNoCiclo > 0)
        {
            if (!web.estatisticasIrrigacao().registrarCicloConcluido())
                web.registrarEventoFalha(CodigoFalhaIrrigador::ESTATISTICAS_GRAVACAO_FALHOU);
            if (web.registrarIrrigacao(static_cast<uint8_t>(umidade)))
                Serial.println("Irrigacao registrada no historico persistente");
            else
            {
                Serial.println("Falha ao registrar irrigacao no historico");
                web.registrarEventoFalha(CodigoFalhaIrrigador::HISTORICO_IRRIGACAO_GRAVACAO_FALHOU);
            }
        }
        return;
    }

    if (!cicloIrrigacaoSolicitado)
        return;

    if (!aguaDisponivel)
    {
        definirBomba(false, "Bomba DESLIGADA - sem agua no reservatorio");
        faseBomba = FaseBomba::AGUARDANDO_AGUA;
        return;
    }

    if (faseBomba == FaseBomba::INATIVA || faseBomba == FaseBomba::AGUARDANDO_AGUA)
    {
        if (pulsosBombaNoCiclo >= Config::MAX_PULSOS_BOMBA_POR_CICLO)
        {
            cicloIrrigacaoSolicitado = false;
            falhaLimiteIrrigacao = true;
            if (!web.estatisticasIrrigacao().registrarFalhaLimite())
                web.registrarEventoFalha(CodigoFalhaIrrigador::ESTATISTICAS_GRAVACAO_FALHOU);
            web.registrarEventoFalha(CodigoFalhaIrrigador::LIMITE_PULSOS_ATINGIDO,
                                     pulsosBombaNoCiclo);
            faseBomba = FaseBomba::FALHA_LIMITE;
            definirBomba(false, "Bomba DESLIGADA - limite de pulsos atingido");
            Serial.println("FALHA: limite de pulsos por ciclo; verifique sensor, bomba e irrigacao. Reinicie apos inspecao.");
            return;
        }

        faseBomba = FaseBomba::PULSO;
        instanteFaseBomba = agora;
        ++pulsosBombaNoCiclo;
        Serial.print("Pulso de irrigacao ");
        Serial.print(pulsosBombaNoCiclo);
        Serial.print("/");
        Serial.println(Config::MAX_PULSOS_BOMBA_POR_CICLO);
        definirBomba(true, "Bomba LIGADA - pulso de irrigacao");
        return;
    }

    if (faseBomba == FaseBomba::PULSO &&
        (agora - instanteFaseBomba) >= Config::DURACAO_PULSO_BOMBA_MS)
    {
        if (pulsosBombaNoCiclo >= Config::MAX_PULSOS_BOMBA_POR_CICLO &&
            umidade < Config::UMIDADE_BOMBA_DESLIGA)
        {
            cicloIrrigacaoSolicitado = false;
            falhaLimiteIrrigacao = true;
            if (!web.estatisticasIrrigacao().registrarFalhaLimite())
                web.registrarEventoFalha(CodigoFalhaIrrigador::ESTATISTICAS_GRAVACAO_FALHOU);
            web.registrarEventoFalha(CodigoFalhaIrrigador::LIMITE_PULSOS_ATINGIDO,
                                     pulsosBombaNoCiclo);
            faseBomba = FaseBomba::FALHA_LIMITE;
            definirBomba(false, "Bomba DESLIGADA - limite de pulsos atingido");
            Serial.println("FALHA: limite de pulsos por ciclo; verifique sensor, bomba e irrigacao. Reinicie apos inspecao.");
            return;
        }

        definirBomba(false, "Bomba DESLIGADA - inicio da absorcao");
        faseBomba = FaseBomba::ABSORCAO;
        instanteFaseBomba = agora;
        return;
    }

    if (faseBomba == FaseBomba::ABSORCAO &&
        (agora - instanteFaseBomba) >= Config::TEMPO_ABSORCAO_BOMBA_MS)
    {
        faseBomba = FaseBomba::PULSO;
        instanteFaseBomba = agora;
        ++pulsosBombaNoCiclo;
        Serial.print("Pulso de irrigacao ");
        Serial.print(pulsosBombaNoCiclo);
        Serial.print("/");
        Serial.println(Config::MAX_PULSOS_BOMBA_POR_CICLO);
        definirBomba(true, "Bomba LIGADA - novo pulso de irrigacao");
    }
}

void atualizarBuzzer(int umidade, bool aguaDisponivel, bool habilitado)
{
    const uint32_t agora = millis();
    TipoAvisoBuzzer novoTipoAviso = TipoAvisoBuzzer::SILENCIO;

    if (habilitado)
    {
        if (!aguaDisponivel)
            novoTipoAviso = TipoAvisoBuzzer::SEM_AGUA;
        else if (umidade < Config::LIMITE_SECO)
            novoTipoAviso = TipoAvisoBuzzer::SOLO_SECO;
    }

    if (novoTipoAviso != tipoAvisoBuzzer)
    {
        noTone(Config::PIN_BUZZER);
        tipoAvisoBuzzer = novoTipoAviso;
        primeiroBeepPendente = novoTipoAviso != TipoAvisoBuzzer::SILENCIO;
        instanteUltimoBeep = agora;
    }

    if (tipoAvisoBuzzer == TipoAvisoBuzzer::SILENCIO)
        return;

    const bool faltaAgua = tipoAvisoBuzzer == TipoAvisoBuzzer::SEM_AGUA;
    const uint32_t duracao = faltaAgua ? Config::TEMPO_BEEP_SEM_AGUA_MS : Config::TEMPO_BEEP_MS;
    const uint32_t intervalo = faltaAgua ? Config::INTERVALO_BEEP_SEM_AGUA_MS : Config::INTERVALO_BEEP_MS;
    const unsigned int frequencia = faltaAgua
        ? Config::FREQUENCIA_BUZZER_SEM_AGUA_HZ
        : Config::FREQUENCIA_BUZZER_HZ;

    if (primeiroBeepPendente || (agora - instanteUltimoBeep) >= intervalo)
    {
        primeiroBeepPendente = false;
        instanteUltimoBeep = agora;
        tone(Config::PIN_BUZZER, frequencia, duracao);
    }
}

bool botaoPaginaPressionado()
{
    const bool leitura = digitalRead(Config::PIN_BOTAO_PAGINA);

    if (leitura != botaoAnterior)
    {
        botaoAnterior = leitura;
        instanteMudancaBotao = millis();
    }

    if ((millis() - instanteMudancaBotao) >= Config::DEBOUNCE_BOTAO_MS &&
        leitura != botaoEstavel)
    {
        botaoEstavel = leitura;
        return botaoEstavel == LOW;
    }

    return false;
}

void setup()
{
    digitalWrite(Config::PIN_RELE_BOMBA, Config::RELE_BOMBA_DESLIGADO);
    pinMode(Config::PIN_RELE_BOMBA, OUTPUT);
    digitalWrite(Config::PIN_RELE_BOMBA, Config::RELE_BOMBA_DESLIGADO);

    Serial.begin(Config::SERIAL_BAUDRATE);
    pinMode(Config::PIN_BUZZER, OUTPUT);
    noTone(Config::PIN_BUZZER);
    sensorNivelAgua.iniciar();
    pinMode(Config::PIN_BOTAO_PAGINA, INPUT_PULLUP);
    botaoAnterior = digitalRead(Config::PIN_BOTAO_PAGINA);
    botaoEstavel = botaoAnterior;
    instanteMudancaBotao = millis();

    EEPROM.begin(IrrigadorSettings::EEPROM_BYTES);
    if (!historicoFalhas.begin())
        Serial.println(F("[FALHAS] Nao foi possivel iniciar o historico persistente."));
    const String motivoReset = ESP.getResetReason();
    Serial.print(F("[BOOT] Motivo do reset: "));
    Serial.println(motivoReset);
    if (!historicoFalhas.registrar(CodigoFalhaIrrigador::INICIO,
                                  classificarMotivoReset(motivoReset), 0))
        Serial.println(F("[FALHAS] Nao foi possivel salvar o evento de inicializacao."));

    if (!oled.iniciar())
    {
        Serial.println("Falha ao iniciar OLED");
        oledDisponivel = false;
        if (!historicoFalhas.registrar(CodigoFalhaIrrigador::OLED_INDISPONIVEL, 0, 0))
            Serial.println(F("[FALHAS] Nao foi possivel salvar a falha do OLED."));
    }
    else
        oledDisponivel = true;

    if (!web.begin())
        Serial.println("Falha ao iniciar configuracao de rede/EEPROM; irrigacao local continua ativa.");

    Serial.println("Sistema iniciado");
}

void loop()
{
    static int raw = 0;
    static int umidade = 0;
    static uint32_t ultimaLeitura = 0;
    static bool primeiraLeitura = true;
    static bool aguaDisponivel = false;
    static bool primeiraLeituraNivel = true;
    static bool falhaADC = false;
    static uint8_t leiturasADCInvalidas = 0;
    bool atualizarTela = false;

    const uint8_t nivelBruto = sensorNivelAgua.lerNivelBruto();
    const bool nivelAtual = nivelBruto == Config::NIVEL_AGUA_PRESENTE;
    if (primeiraLeituraNivel || nivelAtual != aguaDisponivel)
    {
        const bool primeiraLeitura = primeiraLeituraNivel;
        primeiraLeituraNivel = false;
        aguaDisponivel = nivelAtual;
        if (!aguaDisponivel)
        {
            if (!primeiraLeitura &&
                !web.estatisticasIrrigacao().registrarReservatorioVazio())
                web.registrarEventoFalha(CodigoFalhaIrrigador::ESTATISTICAS_GRAVACAO_FALHOU);
            web.registrarEventoFalha(CodigoFalhaIrrigador::RESERVATORIO_VAZIO,
                                     primeiraLeitura ? 1 : 0);
        }
        else if (!primeiraLeitura)
            web.registrarEventoFalha(CodigoFalhaIrrigador::RESERVATORIO_RESTAURADO);
        Serial.print("Nivel do reservatorio: ");
        Serial.println(aguaDisponivel ? "AGUA DETECTADA" : "SEM AGUA");
        atualizarTela = true;
    }

    if (oledDisponivel && botaoPaginaPressionado())
    {
        oled.alternarPagina();
        atualizarTela = true;
    }

    if (oledDisponivel && oled.atualizarTemporizador())
        atualizarTela = true;

    const uint32_t agora = millis();
    if (primeiraLeitura || (agora - ultimaLeitura) >= Config::TEMPO_LEITURA_MS)
    {
        primeiraLeitura = false;
        ultimaLeitura = agora;
        raw = sensor.lerRaw();
        umidade = irrigador.obterUmidade();

        if (raw <= 4 || raw >= 1019)
        {
            if (leiturasADCInvalidas < 5)
                ++leiturasADCInvalidas;
            if (leiturasADCInvalidas >= 5 && !falhaADC)
            {
                falhaADC = true;
                web.registrarEventoFalha(CodigoFalhaIrrigador::ADC_FORA_DA_FAIXA,
                                         static_cast<int16_t>(raw));
            }
        }
        else
        {
            leiturasADCInvalidas = 0;
            if (falhaADC)
            {
                falhaADC = false;
                web.registrarEventoFalha(CodigoFalhaIrrigador::ADC_RESTAURADO,
                                         static_cast<int16_t>(raw));
            }
        }

        Serial.print("ADC: ");
        Serial.print(raw);

        Serial.print("  Umidade: ");
        Serial.print(umidade);
        Serial.print("%  Reservatorio: ");
        Serial.print(aguaDisponivel ? "OK" : "SEM AGUA");
        Serial.print("  D2: ");
        Serial.print(nivelBruto == HIGH ? "HIGH (1)" : "LOW (0)");
        Serial.print("  Bomba: ");
        Serial.println(bombaLigada ? "LIGADA" : "DESLIGADA");

        atualizarTela = true;
    }

    atualizarBomba(umidade, aguaDisponivel);
    atualizarBuzzer(umidade, aguaDisponivel,
                    !otaEmAndamento && (!oledDisponivel || oled.telaPrincipalAtiva()));

    if (oledDisponivel && atualizarTela && !otaEmAndamento)
    {
        oled.mostrar(raw, umidade, irrigador.obterDescricao(), aguaDisponivel, bombaLigada,
                     falhaLimiteIrrigacao, web.wifiConectado(), web.ssidAtual(), web.ipAtual(),
                     web.rssiAtual(), web.statusMqtt() == "Conectado" ? "ON" : "OFF",
                     web.horaAtual(), web.dataAtual(), web.ntpValido(), web.fusoAtual(), web.dstAtivo());
    }

    web.loop(raw, umidade, aguaDisponivel, bombaLigada, falhaLimiteIrrigacao,
             pulsosBombaNoCiclo);

    monitorarConectividade(web.wifiConectado(), monitorRedeInicializado,
                           monitorRedeEstavel, monitorRedeCandidato,
                           monitorRedeJaConectou, monitorRedeDesde,
                           CodigoFalhaIrrigador::WIFI_DESCONECTADO,
                           CodigoFalhaIrrigador::WIFI_RESTAURADO);
    monitorarConectividade(web.statusMqtt() == "Conectado", monitorMqttInicializado,
                           monitorMqttEstavel, monitorMqttCandidato,
                           monitorMqttJaConectou, monitorMqttDesde,
                           CodigoFalhaIrrigador::MQTT_DESCONECTADO,
                           CodigoFalhaIrrigador::MQTT_RESTAURADO);

    delay(1);
}

#pragma once

#include <Arduino.h>
#include <EEPROM.h>
#include <stddef.h>
#include <string.h>
#include "EstatisticasIrrigacao.h"

enum class CodigoFalhaIrrigador : uint8_t
{
    INICIO = 1,
    OLED_INDISPONIVEL,
    HISTORICO_IRRIGACAO_INDISPONIVEL,
    CONFIG_PROMETHEUS_INDISPONIVEL,
    ESTATISTICAS_INDISPONIVEIS,
    RESERVATORIO_VAZIO,
    RESERVATORIO_RESTAURADO,
    LIMITE_PULSOS_ATINGIDO,
    WIFI_DESCONECTADO,
    WIFI_RESTAURADO,
    MQTT_DESCONECTADO,
    MQTT_RESTAURADO,
    ADC_FORA_DA_FAIXA,
    ADC_RESTAURADO,
    OTA_FALHOU,
    HISTORICO_IRRIGACAO_GRAVACAO_FALHOU,
    ESTATISTICAS_GRAVACAO_FALHOU,
    CONFIGURACAO_INDISPONIVEL
};

struct RegistroFalhaIrrigador
{
    uint32_t sequencia;
    uint32_t epoch;
    uint32_t uptimeSegundos;
    int16_t detalhe;
    uint8_t codigo;
    uint8_t severidade;
    uint16_t checksum;
};

struct CabecalhoHistoricoFalhas
{
    uint32_t magic;
    uint8_t versao;
    uint8_t quantidade;
    uint8_t proximo;
    uint8_t reservado;
    uint32_t total;
    uint16_t checksum;
};

class HistoricoFalhas
{
  public:
    static constexpr size_t MAX_EVENTOS = 48;
    static constexpr uint32_t MAGIC = 0x46414C48;

    bool begin()
    {
        if (OFFSET + sizeof(CabecalhoHistoricoFalhas) +
                sizeof(RegistroFalhaIrrigador) * MAX_EVENTOS > IrrigadorSettings::EEPROM_BYTES)
            return false;

        EEPROM.get(OFFSET, cabecalho);
        if (cabecalho.magic == MAGIC && cabecalho.versao == 1 &&
            cabecalho.quantidade <= MAX_EVENTOS && cabecalho.proximo < MAX_EVENTOS &&
            cabecalho.checksum == checksumCabecalho(cabecalho))
        {
            pronto = true;
            return true;
        }

        memset(&cabecalho, 0, sizeof(cabecalho));
        cabecalho.magic = MAGIC;
        cabecalho.versao = 1;
        pronto = salvarCabecalho();
        return pronto;
    }

    bool registrar(CodigoFalhaIrrigador codigo, int16_t detalhe, uint32_t epoch)
    {
        if (!pronto)
            return false;

        RegistroFalhaIrrigador registro{};
        registro.sequencia = cabecalho.total + 1;
        registro.epoch = epoch;
        registro.uptimeSegundos = millis() / 1000UL;
        registro.detalhe = detalhe;
        registro.codigo = static_cast<uint8_t>(codigo);
        registro.severidade = severidade(codigo, detalhe);
        registro.checksum = checksumRegistro(registro);

        const uint8_t indice = cabecalho.proximo;
        RegistroFalhaIrrigador registroAnterior{};
        EEPROM.get(offsetRegistro(indice), registroAnterior);
        const CabecalhoHistoricoFalhas anterior = cabecalho;
        EEPROM.put(offsetRegistro(indice), registro);
        cabecalho.proximo = static_cast<uint8_t>((cabecalho.proximo + 1) % MAX_EVENTOS);
        if (cabecalho.quantidade < MAX_EVENTOS)
            ++cabecalho.quantidade;
        ++cabecalho.total;
        if (salvarCabecalho())
            return true;

        cabecalho = anterior;
        EEPROM.put(offsetRegistro(indice), registroAnterior);
        EEPROM.put(OFFSET, cabecalho);
        return false;
    }

    uint8_t quantidade() const { return cabecalho.quantidade; }
    uint32_t total() const { return cabecalho.total; }
    bool disponivel() const { return pronto; }

    String json() const
    {
        String resultado = "{\"capacity\":" + String(MAX_EVENTOS) +
                           ",\"count\":" + String(cabecalho.quantidade) +
                           ",\"total_recorded\":" + String(cabecalho.total) +
                           ",\"older_events_overwritten\":" +
                           String(cabecalho.total > MAX_EVENTOS ? cabecalho.total - MAX_EVENTOS : 0) +
                           ",\"events\":[";

        bool primeiro = true;
        for (uint8_t i = 0; i < cabecalho.quantidade; ++i)
        {
            const uint8_t indice = static_cast<uint8_t>(
                (cabecalho.proximo + MAX_EVENTOS - cabecalho.quantidade + i) % MAX_EVENTOS);
            RegistroFalhaIrrigador registro{};
            EEPROM.get(offsetRegistro(indice), registro);
            if (registro.checksum != checksumRegistro(registro))
                continue;

            if (!primeiro)
                resultado += ",";
            primeiro = false;
            resultado += "{\"sequence\":" + String(registro.sequencia) +
                         ",\"epoch\":" + String(registro.epoch) +
                         ",\"uptime_seconds\":" + String(registro.uptimeSegundos) +
                         ",\"code\":\"" + nome(static_cast<CodigoFalhaIrrigador>(registro.codigo)) +
                         "\",\"severity\":\"" + nomeSeveridade(registro.severidade) +
                         "\",\"detail\":" + String(registro.detalhe);
            if (static_cast<CodigoFalhaIrrigador>(registro.codigo) == CodigoFalhaIrrigador::INICIO)
            {
                resultado += ",\"reset_cause\":\"";
                resultado += nomeReset(registro.detalhe);
                resultado += "\"";
            }
            resultado += "}";
        }
        resultado += "]}";
        return resultado;
    }

    String metricasPrometheus() const
    {
        uint8_t contagens[19] = {};
        for (uint8_t i = 0; i < cabecalho.quantidade; ++i)
        {
            const uint8_t indice = static_cast<uint8_t>(
                (cabecalho.proximo + MAX_EVENTOS - cabecalho.quantidade + i) % MAX_EVENTOS);
            RegistroFalhaIrrigador registro{};
            EEPROM.get(offsetRegistro(indice), registro);
            if (registro.checksum == checksumRegistro(registro) && registro.codigo < 19)
                ++contagens[registro.codigo];
        }

        String metricas = "# HELP irrigador_fault_history_total Total de eventos registrados no historico de falhas.\n"
                          "# TYPE irrigador_fault_history_total counter\nirrigador_fault_history_total ";
        metricas += String(cabecalho.total) +
                    "\n# HELP irrigador_fault_events_retained Eventos ainda presentes no historico circular, por codigo.\n"
                    "# TYPE irrigador_fault_events_retained gauge\n";
        for (uint8_t codigo = 1; codigo < 19; ++codigo)
        {
            if (contagens[codigo])
            {
                metricas += "irrigador_fault_events_retained{code=\"";
                metricas += nome(static_cast<CodigoFalhaIrrigador>(codigo));
                metricas += "\"} ";
                metricas += String(contagens[codigo]) + "\n";
            }
        }
        return metricas;
    }

  private:
    static constexpr size_t OFFSET = sizeof(IrrigadorPersistencia) +
                                     sizeof(DadosHistoricoIrrigacao) +
                                     sizeof(PrometheusPersistencia) +
                                     sizeof(DadosEstatisticasIrrigacao);
    CabecalhoHistoricoFalhas cabecalho{};
    bool pronto = false;

    static size_t offsetRegistro(uint8_t indice)
    {
        return OFFSET + sizeof(CabecalhoHistoricoFalhas) +
               sizeof(RegistroFalhaIrrigador) * indice;
    }

    bool salvarCabecalho()
    {
        cabecalho.magic = MAGIC;
        cabecalho.versao = 1;
        cabecalho.checksum = 0;
        cabecalho.checksum = checksumCabecalho(cabecalho);
        EEPROM.put(OFFSET, cabecalho);
        return EEPROM.commit();
    }

    static uint16_t checksumRegistro(const RegistroFalhaIrrigador& valor)
    {
        const uint8_t* bytes = reinterpret_cast<const uint8_t*>(&valor);
        const size_t limite = offsetof(RegistroFalhaIrrigador, checksum);
        uint16_t hash = 0x3C91;
        for (size_t i = 0; i < limite; ++i)
            hash = static_cast<uint16_t>((hash << 5) ^ (hash >> 11) ^ bytes[i]);
        return hash;
    }

    static uint16_t checksumCabecalho(const CabecalhoHistoricoFalhas& valor)
    {
        const uint8_t* bytes = reinterpret_cast<const uint8_t*>(&valor);
        const size_t limite = offsetof(CabecalhoHistoricoFalhas, checksum);
        uint16_t hash = 0x714B;
        for (size_t i = 0; i < limite; ++i)
            hash = static_cast<uint16_t>((hash << 5) ^ (hash >> 11) ^ bytes[i]);
        return hash;
    }

    static uint8_t severidade(CodigoFalhaIrrigador codigo, int16_t detalhe)
    {
        if (codigo == CodigoFalhaIrrigador::INICIO)
            return detalhe == 1 || detalhe == 4 || detalhe == 5 ? 0 :
                   (detalhe == 2 || detalhe == 3 || detalhe == 7 ? 2 : 1);
        switch (codigo)
        {
        case CodigoFalhaIrrigador::RESERVATORIO_RESTAURADO:
        case CodigoFalhaIrrigador::WIFI_RESTAURADO:
        case CodigoFalhaIrrigador::MQTT_RESTAURADO:
        case CodigoFalhaIrrigador::ADC_RESTAURADO:
            return 0;
        case CodigoFalhaIrrigador::RESERVATORIO_VAZIO:
        case CodigoFalhaIrrigador::WIFI_DESCONECTADO:
        case CodigoFalhaIrrigador::MQTT_DESCONECTADO:
        case CodigoFalhaIrrigador::ADC_FORA_DA_FAIXA:
            return 1;
        default:
            return 2;
        }
    }

    static const char* nome(CodigoFalhaIrrigador codigo)
    {
        switch (codigo)
        {
        case CodigoFalhaIrrigador::INICIO: return "DEVICE_BOOT";
        case CodigoFalhaIrrigador::OLED_INDISPONIVEL: return "OLED_UNAVAILABLE";
        case CodigoFalhaIrrigador::HISTORICO_IRRIGACAO_INDISPONIVEL: return "IRRIGATION_HISTORY_UNAVAILABLE";
        case CodigoFalhaIrrigador::CONFIG_PROMETHEUS_INDISPONIVEL: return "PROMETHEUS_CONFIG_UNAVAILABLE";
        case CodigoFalhaIrrigador::ESTATISTICAS_INDISPONIVEIS: return "STATISTICS_UNAVAILABLE";
        case CodigoFalhaIrrigador::RESERVATORIO_VAZIO: return "RESERVOIR_EMPTY";
        case CodigoFalhaIrrigador::RESERVATORIO_RESTAURADO: return "RESERVOIR_RESTORED";
        case CodigoFalhaIrrigador::LIMITE_PULSOS_ATINGIDO: return "PUMP_PULSE_LIMIT_REACHED";
        case CodigoFalhaIrrigador::WIFI_DESCONECTADO: return "WIFI_DISCONNECTED";
        case CodigoFalhaIrrigador::WIFI_RESTAURADO: return "WIFI_RESTORED";
        case CodigoFalhaIrrigador::MQTT_DESCONECTADO: return "MQTT_DISCONNECTED";
        case CodigoFalhaIrrigador::MQTT_RESTAURADO: return "MQTT_RESTORED";
        case CodigoFalhaIrrigador::ADC_FORA_DA_FAIXA: return "SOIL_ADC_OUT_OF_RANGE";
        case CodigoFalhaIrrigador::ADC_RESTAURADO: return "SOIL_ADC_RESTORED";
        case CodigoFalhaIrrigador::OTA_FALHOU: return "OTA_FAILED";
        case CodigoFalhaIrrigador::HISTORICO_IRRIGACAO_GRAVACAO_FALHOU: return "IRRIGATION_HISTORY_SAVE_FAILED";
        case CodigoFalhaIrrigador::ESTATISTICAS_GRAVACAO_FALHOU: return "STATISTICS_SAVE_FAILED";
        case CodigoFalhaIrrigador::CONFIGURACAO_INDISPONIVEL: return "SETTINGS_UNAVAILABLE";
        default: return "UNKNOWN_EVENT";
        }
    }

    static const char* nomeSeveridade(uint8_t valor)
    {
        return valor == 0 ? "info" : (valor == 1 ? "warning" : "error");
    }

    static const char* nomeReset(int16_t valor)
    {
        switch (valor)
        {
        case 1: return "power_on";
        case 2: return "hardware_watchdog";
        case 3: return "exception";
        case 4: return "software_restart";
        case 5: return "deep_sleep";
        case 6: return "external_reset";
        case 7: return "software_watchdog";
        default: return "unknown";
        }
    }
};

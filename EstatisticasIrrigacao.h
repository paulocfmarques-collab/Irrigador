#pragma once

#include <Arduino.h>
#include <EEPROM.h>
#include <stddef.h>
#include <string.h>
#include "PrometheusSettings.h"

struct DadosEstatisticasIrrigacao
{
    uint32_t magic;
    uint8_t versao;
    uint8_t reservado[3];
    uint32_t ciclosIniciados;
    uint32_t ciclosConcluidos;
    uint32_t acionamentosBomba;
    uint64_t tempoBombaMs;
    uint32_t eventosReservatorioVazio;
    uint32_t falhasLimite;
    uint16_t checksum;
};

class EstatisticasIrrigacao
{
  public:
    static constexpr uint32_t MAGIC = 0x45535449;
    DadosEstatisticasIrrigacao dados{};

    bool begin()
    {
        if (OFFSET + sizeof(DadosEstatisticasIrrigacao) > IrrigadorSettings::EEPROM_BYTES)
            return false;

        EEPROM.get(OFFSET, dados);
        if (dados.magic == MAGIC && dados.versao == 1 &&
            dados.checksum == calcularChecksum(dados))
        {
            pronto = true;
            return true;
        }

        memset(&dados, 0, sizeof(dados));
        dados.magic = MAGIC;
        dados.versao = 1;
        pronto = salvar();
        return pronto;
    }

    bool registrarCicloIniciado()
    {
        if (!pronto) return false;
        ++dados.ciclosIniciados;
        return salvar();
    }

    bool registrarCicloConcluido()
    {
        if (!pronto) return false;
        ++dados.ciclosConcluidos;
        return salvar();
    }

    bool registrarBombaLigada()
    {
        if (!pronto) return false;
        ++dados.acionamentosBomba;
        inicioBombaMs = millis();
        bombaContabilizada = true;
        return salvar();
    }

    bool registrarBombaDesligada()
    {
        if (!pronto || !bombaContabilizada) return true;
        dados.tempoBombaMs += static_cast<uint32_t>(millis() - inicioBombaMs);
        bombaContabilizada = false;
        return salvar();
    }

    bool registrarReservatorioVazio()
    {
        if (!pronto) return false;
        ++dados.eventosReservatorioVazio;
        return salvar();
    }

    bool registrarFalhaLimite()
    {
        if (!pronto) return false;
        ++dados.falhasLimite;
        return salvar();
    }

    bool zerar(bool bombaLigadaAgora)
    {
        if (!pronto) return false;
        const DadosEstatisticasIrrigacao anterior = dados;
        const bool bombaAnteriormenteContabilizada = bombaContabilizada;
        const uint32_t inicioBombaAnteriorMs = inicioBombaMs;
        memset(&dados, 0, sizeof(dados));
        dados.magic = MAGIC;
        dados.versao = 1;
        bombaContabilizada = bombaLigadaAgora;
        inicioBombaMs = millis();
        if (salvar())
            return true;
        dados = anterior;
        bombaContabilizada = bombaAnteriormenteContabilizada;
        inicioBombaMs = inicioBombaAnteriorMs;
        return false;
    }

    uint64_t tempoBombaTotalMs() const
    {
        const uint32_t tempoAtual = bombaContabilizada
                                        ? static_cast<uint32_t>(millis() - inicioBombaMs)
                                        : 0;
        return dados.tempoBombaMs + tempoAtual;
    }

    String json() const
    {
        return "{\"cycles_started\":" + String(dados.ciclosIniciados) +
               ",\"cycles_completed\":" + String(dados.ciclosConcluidos) +
               ",\"pump_activations\":" + String(dados.acionamentosBomba) +
               ",\"pump_runtime_seconds\":" +
                   String(static_cast<double>(tempoBombaTotalMs()) / 1000.0, 3) +
               ",\"reservoir_empty_events\":" + String(dados.eventosReservatorioVazio) +
               ",\"irrigation_limit_faults\":" + String(dados.falhasLimite) + "}";
    }

  private:
    static constexpr size_t OFFSET = sizeof(IrrigadorPersistencia) +
                                     sizeof(DadosHistoricoIrrigacao) +
                                     sizeof(PrometheusPersistencia);
    bool pronto = false;
    bool bombaContabilizada = false;
    uint32_t inicioBombaMs = 0;

    bool salvar()
    {
        dados.magic = MAGIC;
        dados.versao = 1;
        dados.checksum = 0;
        dados.checksum = calcularChecksum(dados);
        EEPROM.put(OFFSET, dados);
        return EEPROM.commit();
    }

    static uint16_t calcularChecksum(const DadosEstatisticasIrrigacao& valor)
    {
        const uint8_t* bytes = reinterpret_cast<const uint8_t*>(&valor);
        const size_t limite = offsetof(DadosEstatisticasIrrigacao, checksum);
        uint16_t hash = 0x5A27;
        for (size_t i = 0; i < limite; ++i)
            hash = static_cast<uint16_t>((hash << 5) ^ (hash >> 11) ^ bytes[i]);
        return hash;
    }
};

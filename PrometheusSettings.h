#pragma once

#include <Arduino.h>
#include <EEPROM.h>
#include <stddef.h>
#include <string.h>
#include "HistoricoIrrigacao.h"

struct PrometheusPersistencia
{
    uint32_t magic;
    uint8_t versao;
    uint8_t habilitado;
    uint16_t portaMetricas;
    uint16_t intervalo;
    char hostServidor[96];
    uint16_t checksum;
};

class PrometheusSettings
{
  public:
    static constexpr uint32_t MAGIC = 0x50524D49;
    PrometheusPersistencia dados{};

    bool begin()
    {
        if (OFFSET + sizeof(PrometheusPersistencia) > IrrigadorSettings::EEPROM_BYTES)
            return false;

        EEPROM.get(OFFSET, dados);
        if (dados.magic == MAGIC && dados.versao == 1 && dados.habilitado <= 1 &&
            dados.portaMetricas > 0 && dados.intervalo >= 5 && dados.intervalo <= 3600 &&
            memchr(dados.hostServidor, 0, sizeof(dados.hostServidor)) &&
            dados.checksum == calcularChecksum(dados))
            return true;

        memset(&dados, 0, sizeof(dados));
        dados.magic = MAGIC;
        dados.versao = 1;
        dados.habilitado = 1;
        dados.portaMetricas = 80;
        dados.intervalo = 15;
        return salvar();
    }

    bool salvar()
    {
        dados.magic = MAGIC;
        dados.versao = 1;
        dados.checksum = 0;
        dados.checksum = calcularChecksum(dados);
        EEPROM.put(OFFSET, dados);
        return EEPROM.commit();
    }

  private:
    static constexpr size_t OFFSET = sizeof(IrrigadorPersistencia) + sizeof(DadosHistoricoIrrigacao);

    static uint16_t calcularChecksum(const PrometheusPersistencia& valor)
    {
        const uint8_t* bytes = reinterpret_cast<const uint8_t*>(&valor);
        const size_t limite = offsetof(PrometheusPersistencia, checksum);
        uint16_t hash = 0x3C91;
        for (size_t i = 0; i < limite; ++i)
            hash = static_cast<uint16_t>((hash << 5) ^ (hash >> 11) ^ bytes[i]);
        return hash;
    }
};

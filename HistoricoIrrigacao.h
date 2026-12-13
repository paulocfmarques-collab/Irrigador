#pragma once

#include <Arduino.h>
#include <EEPROM.h>
#include <stddef.h>
#include <string.h>
#include "IrrigadorSettings.h"

struct RegistroIrrigacao
{
    uint32_t epoch;
    uint8_t umidade;
    uint8_t reservado[3];
};

struct DadosHistoricoIrrigacao
{
    uint32_t magic;
    uint8_t versao;
    uint8_t quantidade;
    uint8_t proxima;
    uint8_t reservado;
    RegistroIrrigacao registros[10];
    uint16_t checksum;
};

class HistoricoIrrigacao
{
  public:
    static constexpr uint32_t MAGIC = 0x49524853;
    static constexpr size_t MAX_REGISTROS = 10;

    bool begin()
    {
        if (sizeof(IrrigadorPersistencia) + sizeof(DadosHistoricoIrrigacao) > IrrigadorSettings::EEPROM_BYTES)
            return false;

        EEPROM.get(OFFSET, dados);
        if (dados.magic == MAGIC && dados.versao == 1 && dados.quantidade <= MAX_REGISTROS &&
            dados.proxima < MAX_REGISTROS && dados.checksum == calcularChecksum(dados))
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

    bool adicionar(uint32_t epoch, uint8_t umidade)
    {
        if (!pronto)
            return false;
        dados.registros[dados.proxima] = {epoch, umidade, {0, 0, 0}};
        dados.proxima = static_cast<uint8_t>((dados.proxima + 1) % MAX_REGISTROS);
        if (dados.quantidade < MAX_REGISTROS)
            ++dados.quantidade;
        return salvar();
    }

    uint8_t quantidade() const { return dados.quantidade; }
    bool disponivel() const { return pronto; }

    RegistroIrrigacao maisRecente(uint8_t indice) const
    {
        if (indice >= dados.quantidade)
            return {};
        const int posicao = (static_cast<int>(dados.proxima) - 1 - indice + MAX_REGISTROS) % MAX_REGISTROS;
        return dados.registros[posicao];
    }

  private:
    static constexpr size_t OFFSET = sizeof(IrrigadorPersistencia);
    DadosHistoricoIrrigacao dados{};
    bool pronto = false;

    bool salvar()
    {
        dados.checksum = 0;
        dados.checksum = calcularChecksum(dados);
        EEPROM.put(OFFSET, dados);
        return EEPROM.commit();
    }

    static uint16_t calcularChecksum(const DadosHistoricoIrrigacao& valor)
    {
        const uint8_t* bytes = reinterpret_cast<const uint8_t*>(&valor);
        const size_t limite = offsetof(DadosHistoricoIrrigacao, checksum);
        uint16_t hash = 0x6D31;
        for (size_t i = 0; i < limite; ++i)
            hash = static_cast<uint16_t>((hash << 5) ^ (hash >> 11) ^ bytes[i]);
        return hash;
    }
};

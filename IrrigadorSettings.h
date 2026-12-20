#pragma once

#include <Arduino.h>
#include <EEPROM.h>
#include <stddef.h>
#include <string.h>
#include "config.h"

struct IrrigadorPersistencia
{
    uint32_t magic;
    uint8_t versao;
    int8_t fuso;
    uint8_t horarioVerao;
    uint8_t mqttHabilitado;
    uint8_t prometheusHabilitado;
    uint8_t reservado;
    uint16_t portaMqtt;
    uint16_t intervaloMqtt;
    uint16_t intervaloPrometheus;
    char ssid[5][33];
    char senhaWifi[5][65];
    char hostMqtt[96];
    char usuarioMqtt[32];
    char senhaMqtt[64];
    uint16_t checksum;
};

class IrrigadorSettings
{
  public:
    // Inclui uma área circular para o histórico persistente de falhas.
    static constexpr size_t EEPROM_BYTES = 2048;
    static constexpr uint32_t MAGIC = 0x49525247;
    IrrigadorPersistencia dados{};

    bool begin()
    {
        if (sizeof(IrrigadorPersistencia) > EEPROM_BYTES)
            return false;

        EEPROM.begin(EEPROM_BYTES);

        EEPROM.get(0, dados);
        const bool valido = dados.magic == MAGIC && dados.versao == 1 &&
                            dados.checksum == calcularChecksum(dados) && dados.fuso >= -12 &&
                            dados.fuso <= 14 && dados.portaMqtt > 0 && dados.intervaloMqtt >= 5 &&
                            dados.intervaloMqtt <= 3600 && dados.intervaloPrometheus >= 5 &&
                            dados.intervaloPrometheus <= 3600 && stringsTerminadasEmNulo();
        if (valido)
            return true;

        dados = {};
        dados.magic = MAGIC;
        dados.versao = 1;
        dados.fuso = Config::FUSO_HORARIO_PADRAO;
        dados.portaMqtt = 1883;
        dados.intervaloMqtt = 30;
        dados.intervaloPrometheus = 15;
        dados.prometheusHabilitado = 1;
        return save();
    }

    bool save()
    {
        dados.magic = MAGIC;
        dados.versao = 1;
        dados.checksum = 0;
        dados.checksum = calcularChecksum(dados);
        EEPROM.put(0, dados);
        return EEPROM.commit();
    }

    void clearNetworks()
    {
        memset(dados.ssid, 0, sizeof(dados.ssid));
        memset(dados.senhaWifi, 0, sizeof(dados.senhaWifi));
        save();
    }

  private:
    static uint16_t calcularChecksum(const IrrigadorPersistencia& valor)
    {
        const uint8_t* bytes = reinterpret_cast<const uint8_t*>(&valor);
        const size_t limite = offsetof(IrrigadorPersistencia, checksum);
        uint16_t hash = 0xA55A;
        for (size_t i = 0; i < limite; ++i)
            hash = static_cast<uint16_t>((hash << 5) ^ (hash >> 11) ^ bytes[i]);
        return hash;
    }

    bool stringsTerminadasEmNulo() const
    {
        for (uint8_t i = 0; i < 5; ++i)
            if (!memchr(dados.ssid[i], 0, sizeof(dados.ssid[i])) ||
                !memchr(dados.senhaWifi[i], 0, sizeof(dados.senhaWifi[i])))
                return false;
        return memchr(dados.hostMqtt, 0, sizeof(dados.hostMqtt)) &&
               memchr(dados.usuarioMqtt, 0, sizeof(dados.usuarioMqtt)) &&
               memchr(dados.senhaMqtt, 0, sizeof(dados.senhaMqtt));
    }
};

#include "Irrigador.h"
#include "config.h"

Irrigador::Irrigador(SensorSolo& sensor) : sensor(sensor)
{
}

int Irrigador::obterUmidade()
{
    return sensor.lerPercentual();
}

EstadoSolo Irrigador::obterEstado()
{
    int umidade = obterUmidade();

    if (umidade < Config::LIMITE_MUITO_SECO)
        return EstadoSolo::MUITO_SECO;

    if (umidade < Config::LIMITE_SECO)
        return EstadoSolo::SECO;

    if (umidade < Config::LIMITE_IDEAL)
        return EstadoSolo::IDEAL;

    return EstadoSolo::UMIDO;
}

const char* Irrigador::obterDescricao()
{
    switch (obterEstado())
    {
    case EstadoSolo::MUITO_SECO:
        return Config::MUITO_SECO;

    case EstadoSolo::SECO:
        return Config::SECO;

    case EstadoSolo::IDEAL:
        return Config::IDEAL;

    case EstadoSolo::UMIDO:
        return Config::UMIDO;

    default:
        return "N/A";
    }
}
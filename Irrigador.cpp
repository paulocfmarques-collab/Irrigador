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

    if (umidade < Config::LIMITE_IDEAL_INICIO)
        return EstadoSolo::ABAIXO_IDEAL;

    if (umidade < Config::LIMITE_IDEAL)
        return EstadoSolo::IDEAL;

    if (umidade <= Config::LIMITE_ENCHARCADO)
        return EstadoSolo::UMIDO;

    return EstadoSolo::ENCHARCADO;
}

const char* Irrigador::obterDescricao()
{
    switch (obterEstado())
    {
    case EstadoSolo::MUITO_SECO:
        return Config::MUITO_SECO;

    case EstadoSolo::SECO:
        return Config::SECO;

    case EstadoSolo::ABAIXO_IDEAL:
        return Config::ABAIXO_IDEAL;

    case EstadoSolo::IDEAL:
        return Config::IDEAL;

    case EstadoSolo::UMIDO:
        return Config::UMIDO;

    case EstadoSolo::ENCHARCADO:
        return Config::ENCHARCADO;

    default:
        return "N/A";
    }
}

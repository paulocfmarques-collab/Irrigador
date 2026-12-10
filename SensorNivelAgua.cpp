#include "SensorNivelAgua.h"
#include "config.h"

SensorNivelAgua::SensorNivelAgua() : pino(Config::PIN_SENSOR_NIVEL_AGUA)
{
}

void SensorNivelAgua::iniciar()
{
    // O sensor PNP precisa de um resistor externo de pull-down após o divisor.
    pinMode(pino, INPUT);
}

uint8_t SensorNivelAgua::lerNivelBruto() const
{
    return digitalRead(pino);
}

bool SensorNivelAgua::aguaDisponivel() const
{
    return lerNivelBruto() == Config::NIVEL_AGUA_PRESENTE;
}

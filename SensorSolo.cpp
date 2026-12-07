#include "SensorSolo.h"
#include "config.h"

SensorSolo::SensorSolo()
{
    pino = Config::PIN_SENSOR_SOLO;
    leituraSeco = Config::SENSOR_SECO;
    leituraMolhado = Config::SENSOR_MOLHADO;
}

int SensorSolo::lerRaw()
{
    return analogRead(pino);
}

int SensorSolo::lerPercentual()
{
    int valor = lerRaw();

    int percentual = map(valor, leituraSeco, leituraMolhado, 0, 100);

    return constrain(percentual, 0, 100);
}
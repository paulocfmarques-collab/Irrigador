#pragma once

#include <Arduino.h>

class SensorSolo
{
  private:
    uint8_t pino;
    int leituraSeco;
    int leituraMolhado;

  public:
    SensorSolo();

    int lerRaw();
    int lerPercentual();
};
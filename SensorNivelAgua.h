#pragma once

#include <Arduino.h>

class SensorNivelAgua
{
  private:
    uint8_t pino;

  public:
    SensorNivelAgua();

    void iniciar();
    uint8_t lerNivelBruto() const;
    bool aguaDisponivel() const;
};

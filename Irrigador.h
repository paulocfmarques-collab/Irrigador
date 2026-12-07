#pragma once

#include "SensorSolo.h"

enum class EstadoSolo
{
    MUITO_SECO,
    SECO,
    IDEAL,
    UMIDO
};

class Irrigador
{
  private:
    SensorSolo& sensor;

  public:
    explicit Irrigador(SensorSolo& sensor);

    int obterUmidade();
    EstadoSolo obterEstado();
    const char* obterDescricao();
};
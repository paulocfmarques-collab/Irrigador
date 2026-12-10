#pragma once

#include <Adafruit_SSD1306.h>

class DisplayOLED
{
  private:
    Adafruit_SSD1306 display;
    uint8_t paginaAtual;

  public:
    DisplayOLED();

    bool iniciar();

    void alternarPagina();
    bool telaPrincipalAtiva() const;
    void mostrar(int leituraRaw, int percentual, const char* estado, bool aguaDisponivel);
};

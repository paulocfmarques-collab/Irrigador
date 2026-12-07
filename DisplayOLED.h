#pragma once

#include <Adafruit_SSD1306.h>

class DisplayOLED
{
  private:
    Adafruit_SSD1306 display;

  public:
    DisplayOLED();

    bool iniciar();

    void mostrar(int percentual, const char* estado);
};

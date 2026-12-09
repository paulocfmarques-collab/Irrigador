#include "DisplayOLED.h"
#include "config.h"

#include <Adafruit_GFX.h>
#include <Wire.h>

DisplayOLED::DisplayOLED() : display(Config::OLED_WIDTH, Config::OLED_HEIGHT, &Wire, -1), paginaAtual(0)
{
}

bool DisplayOLED::iniciar()
{
    Wire.begin(Config::OLED_SDA, Config::OLED_SCL);

    if (!display.begin(SSD1306_SWITCHCAPVCC, Config::OLED_ADDRESS))
    {
        return false;
    }

    display.clearDisplay();
    display.display();

    return true;
}

void DisplayOLED::alternarPagina()
{
    paginaAtual = (paginaAtual + 1) % 2;
}

void DisplayOLED::mostrar(int leituraRaw, int percentual, const char* estado)
{
    display.clearDisplay();

    display.setTextColor(SSD1306_WHITE);

    display.setTextSize(1);
    display.setCursor(0, 0);

    if (paginaAtual == 0)
    {
        display.println(Config::TITULO);

        display.setTextSize(3);
        display.setCursor(0, 18);
        display.print(percentual);
        display.print("%");

        display.setTextSize(1);
        display.setCursor(0, 54);
        display.println(estado);
    }
    else
    {
        display.println("Diagnostico / sensor");

        display.setTextSize(2);
        display.setCursor(0, 16);
        display.print("ADC: ");
        display.println(leituraRaw);

        display.setTextSize(1);
        display.setCursor(0, 40);
        display.print("Seco: ");
        display.println(Config::SENSOR_SECO);
        display.setCursor(0, 50);
        display.print("Molhado: ");
        display.println(Config::SENSOR_MOLHADO);
    }

    display.display();
}

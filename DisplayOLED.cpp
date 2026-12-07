#include "DisplayOLED.h"
#include "config.h"

#include <Adafruit_GFX.h>
#include <Wire.h>

DisplayOLED::DisplayOLED() : display(Config::OLED_WIDTH, Config::OLED_HEIGHT, &Wire, -1)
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

void DisplayOLED::mostrar(int percentual, const char* estado)
{
    display.clearDisplay();

    display.setTextColor(SSD1306_WHITE);

    display.setTextSize(1);
    display.setCursor(0, 0);
    display.println(Config::TITULO);

    display.setTextSize(3);
    display.setCursor(0, 18);
    display.print(percentual);
    display.print("%");

    display.setTextSize(1);
    display.setCursor(0, 54);
    display.println(estado);

    display.display();
}
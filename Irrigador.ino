#include "config.h"
#include "SensorSolo.h"
#include "Irrigador.h"
#include "DisplayOLED.h"

SensorSolo sensor;
Irrigador irrigador(sensor);
DisplayOLED oled;

void setup()
{
    Serial.begin(Config::SERIAL_BAUDRATE);

    if (!oled.iniciar())
    {
        Serial.println("Falha ao iniciar OLED");

        while (true)
        {
            delay(100);
        }
    }

    Serial.println("Sistema iniciado");
}

void loop()
{
    int raw = sensor.lerRaw();
    int umidade = irrigador.obterUmidade();

    Serial.print("ADC: ");
    Serial.print(raw);

    Serial.print("  Umidade: ");
    Serial.print(umidade);
    Serial.println("%");

    oled.mostrar(umidade, irrigador.obterDescricao());

    delay(Config::TEMPO_LEITURA_MS);
}
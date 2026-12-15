#include "DisplayOLED.h"
#include "config.h"

#include <Adafruit_GFX.h>
#include <Wire.h>

DisplayOLED::DisplayOLED()
    : display(Config::OLED_WIDTH, Config::OLED_HEIGHT, &Wire, -1), paginaAtual(0),
      displayLigado(false), instanteUltimaAtividade(0)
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
    displayLigado = true;
    instanteUltimaAtividade = millis();

    return true;
}

void DisplayOLED::ligarTemporariamente()
{
    if (!displayLigado)
    {
        display.ssd1306_command(SSD1306_DISPLAYON);
        displayLigado = true;
    }
    instanteUltimaAtividade = millis();
}

void DisplayOLED::alternarPagina()
{
    if (!displayLigado)
    {
        ligarTemporariamente();
        return;
    }

    paginaAtual = (paginaAtual + 1) % 4;
    ligarTemporariamente();
}

bool DisplayOLED::telaPrincipalAtiva() const
{
    return paginaAtual == 0;
}

bool DisplayOLED::atualizarTemporizador()
{
    if (displayLigado && (millis() - instanteUltimaAtividade) >= Config::TEMPO_TELA_LIGADA_MS)
    {
        display.ssd1306_command(SSD1306_DISPLAYOFF);
        displayLigado = false;
        return true;
    }
    return false;
}

void DisplayOLED::mostrarProgressoOTA(uint8_t percentual)
{
    ligarTemporariamente();
    if (percentual > 100)
        percentual = 100;

    display.clearDisplay();
    display.setTextColor(SSD1306_WHITE);
    display.setTextSize(1);
    display.setCursor(17, 10);
    display.println("Atualizando firmware");
    display.setTextSize(2);
    display.setCursor(46, 25);
    display.print(percentual);
    display.println("%");
    display.drawRect(10, 49, 108, 12, SSD1306_WHITE);
    const uint8_t largura = static_cast<uint8_t>((104UL * percentual) / 100UL);
    if (largura)
        display.fillRect(12, 51, largura, 8, SSD1306_WHITE);
    display.display();
}

void DisplayOLED::mostrarStatusOTA(const char* mensagem)
{
    ligarTemporariamente();
    display.clearDisplay();
    display.setTextColor(SSD1306_WHITE);
    display.setTextSize(1);
    display.setCursor(20, 22);
    display.println("Atualizacao OTA");
    display.setTextSize(2);
    display.setCursor(14, 40);
    display.println(mensagem);
    display.display();
}

void DisplayOLED::mostrar(int leituraRaw, int percentual, const char* estado, bool aguaDisponivel,
                          bool bombaLigada, bool falhaLimiteIrrigacao, bool wifiConectado,
                          const String& ssid, const String& ip, int rssi, const String& mqtt,
                          const String& hora, const String& data, bool ntpValido, int fuso, bool dst)
{
    if (!displayLigado)
        return;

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
        display.setCursor(0, 44);
        display.println(aguaDisponivel ? "Reservatorio: OK" : "SEM AGUA NO RESERV.");
        display.setCursor(0, 56);
        if (falhaLimiteIrrigacao)
            display.println("FALHA: LIMITE BOMBA");
        else
        {
            display.print(estado);
            display.print(" B:");
            display.println(bombaLigada ? "ON" : "OFF");
        }
    }
    else if (paginaAtual == 1)
    {
        display.println("Diagnostico / sensor");

        display.setTextSize(1);
        display.setCursor(0, 17);
        display.print("ADC: ");
        display.println(leituraRaw);

        display.setTextSize(1);
        display.setCursor(0, 34);
        display.print("Seco: ");
        display.println(Config::SENSOR_SECO);
        display.setCursor(0, 44);
        display.print("Molhado: ");
        display.println(Config::SENSOR_MOLHADO);
        display.setCursor(0, 54);
        display.print("Agua: ");
        display.print(aguaDisponivel ? "OK" : "SEM");
        if (falhaLimiteIrrigacao)
            display.println(" FALHA LIMITE");
        else
        {
            display.print(" B:");
            display.println(bombaLigada ? "ON" : "OFF");
        }
    }
    else if (paginaAtual == 2)
    {
        display.println("Rede / Web");
        display.setCursor(0, 16);
        display.print("Wi-Fi: ");
        display.println(wifiConectado ? "CONECTADO" : "PORTAL/AP");
        display.setCursor(0, 28);
        display.print("SSID: ");
        display.println(ssid);
        display.setCursor(0, 40);
        display.print("IP: ");
        display.println(ip);
        display.setCursor(0, 52);
        display.print("RSSI:");
        if (wifiConectado) display.print(rssi);
        else display.print("--");
        display.print(" MQTT:");
        display.println(mqtt);
    }
    else
    {
        display.println("Relogio / NTP");
        display.setTextSize(2);
        display.setCursor(0, 13);
        display.println(hora);
        display.setTextSize(1);
        display.setCursor(0, 33);
        display.print("Data: ");
        display.println(data);
        display.setCursor(0, 43);
        display.print("NTP: ");
        display.print(ntpValido ? "OK" : "PENDENTE");
        display.setCursor(0, 54);
        display.print("UTC");
        display.print(fuso >= 0 ? "+" : "");
        display.print(fuso);
        if (dst) display.print(" + DST");
    }

    display.display();
}

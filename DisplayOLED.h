#pragma once

#include <Adafruit_SSD1306.h>

class DisplayOLED
{
  private:
    Adafruit_SSD1306 display;
    uint8_t paginaAtual;
    bool displayLigado;
    uint32_t instanteUltimaAtividade;

    void ligarTemporariamente();

  public:
    DisplayOLED();

    bool iniciar();

    void alternarPagina();
    bool telaPrincipalAtiva() const;
    bool atualizarTemporizador();
    void mostrarProgressoOTA(uint8_t percentual);
    void mostrarStatusOTA(const char* mensagem);
    void mostrar(int leituraRaw, int percentual, const char* estado, bool aguaDisponivel,
                 bool bombaLigada, bool falhaLimiteIrrigacao, bool wifiConectado,
                 const String& ssid, const String& ip, int rssi, const String& mqtt,
                 const String& hora, const String& data, bool ntpValido, int fuso, bool dst);
};

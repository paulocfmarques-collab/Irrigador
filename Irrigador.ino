#include "config.h"
#include "SensorSolo.h"
#include "Irrigador.h"
#include "DisplayOLED.h"

SensorSolo sensor;
Irrigador irrigador(sensor);
DisplayOLED oled;

bool botaoAnterior = HIGH;
bool botaoEstavel = HIGH;
uint32_t instanteMudancaBotao = 0;

bool botaoPaginaPressionado()
{
    const bool leitura = digitalRead(Config::PIN_BOTAO_PAGINA);

    if (leitura != botaoAnterior)
    {
        botaoAnterior = leitura;
        instanteMudancaBotao = millis();
    }

    if ((millis() - instanteMudancaBotao) >= Config::DEBOUNCE_BOTAO_MS &&
        leitura != botaoEstavel)
    {
        botaoEstavel = leitura;
        return botaoEstavel == LOW;
    }

    return false;
}

void setup()
{
    Serial.begin(Config::SERIAL_BAUDRATE);
    pinMode(Config::PIN_BOTAO_PAGINA, INPUT_PULLUP);
    botaoAnterior = digitalRead(Config::PIN_BOTAO_PAGINA);
    botaoEstavel = botaoAnterior;
    instanteMudancaBotao = millis();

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
    static int raw = 0;
    static int umidade = 0;
    static uint32_t ultimaLeitura = 0;
    static bool primeiraLeitura = true;
    bool atualizarTela = false;

    if (botaoPaginaPressionado())
    {
        oled.alternarPagina();
        atualizarTela = true;
    }

    const uint32_t agora = millis();
    if (primeiraLeitura || (agora - ultimaLeitura) >= Config::TEMPO_LEITURA_MS)
    {
        primeiraLeitura = false;
        ultimaLeitura = agora;
        raw = sensor.lerRaw();
        umidade = irrigador.obterUmidade();

        Serial.print("ADC: ");
        Serial.print(raw);

        Serial.print("  Umidade: ");
        Serial.print(umidade);
        Serial.println("%");

        atualizarTela = true;
    }

    if (atualizarTela)
    {
        oled.mostrar(raw, umidade, irrigador.obterDescricao());
    }

    delay(1);
}

#include "config.h"
#include "SensorSolo.h"
#include "SensorNivelAgua.h"
#include "Irrigador.h"
#include "DisplayOLED.h"

SensorSolo sensor;
SensorNivelAgua sensorNivelAgua;
Irrigador irrigador(sensor);
DisplayOLED oled;

bool botaoAnterior = HIGH;
bool botaoEstavel = HIGH;
uint32_t instanteMudancaBotao = 0;
bool avisoSecoAnterior = false;
uint32_t instanteUltimoBeep = 0;

void atualizarBuzzer(int umidade, bool habilitado)
{
    const uint32_t agora = millis();
    const bool precisaAgua = umidade < Config::LIMITE_SECO;

    if (!habilitado || !precisaAgua)
    {
        noTone(Config::PIN_BUZZER);
        avisoSecoAnterior = false;
        instanteUltimoBeep = 0;
        return;
    }

    if (!avisoSecoAnterior || (agora - instanteUltimoBeep) >= Config::INTERVALO_BEEP_MS)
    {
        avisoSecoAnterior = true;
        instanteUltimoBeep = agora;
        tone(Config::PIN_BUZZER, Config::FREQUENCIA_BUZZER_HZ, Config::TEMPO_BEEP_MS);
    }
}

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
    pinMode(Config::PIN_BUZZER, OUTPUT);
    noTone(Config::PIN_BUZZER);
    sensorNivelAgua.iniciar();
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
    static bool aguaDisponivel = false;
    static bool primeiraLeituraNivel = true;
    bool atualizarTela = false;

    const uint8_t nivelBruto = sensorNivelAgua.lerNivelBruto();
    const bool nivelAtual = nivelBruto == Config::NIVEL_AGUA_PRESENTE;
    if (primeiraLeituraNivel || nivelAtual != aguaDisponivel)
    {
        primeiraLeituraNivel = false;
        aguaDisponivel = nivelAtual;
        Serial.print("Nivel do reservatorio: ");
        Serial.println(aguaDisponivel ? "AGUA DETECTADA" : "SEM AGUA");
        atualizarTela = true;
    }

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
        Serial.print("%  Reservatorio: ");
        Serial.print(aguaDisponivel ? "OK" : "SEM AGUA");
        Serial.print("  D2: ");
        Serial.println(nivelBruto == HIGH ? "HIGH (1)" : "LOW (0)");

        atualizarTela = true;
    }

    atualizarBuzzer(umidade, oled.telaPrincipalAtiva());

    if (atualizarTela)
    {
        oled.mostrar(raw, umidade, irrigador.obterDescricao(), aguaDisponivel);
    }

    delay(1);
}

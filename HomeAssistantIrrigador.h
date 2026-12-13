#pragma once

#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <PubSubClient.h>
#include "IrrigadorSettings.h"

class HomeAssistantIrrigador
{
  public:
    using NtpCallback = void (*)();

    explicit HomeAssistantIrrigador(IrrigadorSettings& armazenamento)
        : settings(armazenamento), cliente(socket)
    {
    }

    void begin(NtpCallback callback)
    {
        sincronizarNtp = callback;
        cliente.setBufferSize(768);
        cliente.setKeepAlive(30);
        instanciaCallback() = this;
        cliente.setCallback(callbackMqtt);
    }

    void update(int adc, int umidade, bool agua, bool bomba, bool falha)
    {
        const uint32_t agora = millis();
        if (!settings.dados.mqttHabilitado || WiFi.status() != WL_CONNECTED ||
            settings.dados.hostMqtt[0] == '\0')
        {
            if (cliente.connected())
                cliente.disconnect();
            return;
        }

        if (!cliente.connected())
        {
            if (agora - ultimaTentativa >= 10000UL)
            {
                ultimaTentativa = agora;
                conectar();
            }
            return;
        }

        cliente.loop();
        if (proximoDiscovery < 6 && agora - ultimoDiscovery >= 150UL)
        {
            ultimoDiscovery = agora;
            if (publicarDiscovery(proximoDiscovery))
                ++proximoDiscovery;
        }

        if (agora - ultimaPublicacao >=
            static_cast<uint32_t>(settings.dados.intervaloMqtt) * 1000UL)
        {
            ultimaPublicacao = agora;
            publicarEstado(adc, umidade, agua, bomba, falha);
        }
    }

    String status()
    {
        if (!settings.dados.mqttHabilitado)
            return "Desativado";
        if (!settings.dados.hostMqtt[0])
            return "Sem broker configurado";
        return cliente.connected() ? "Conectado" : "Desconectado";
    }

    void configurationChanged()
    {
        if (cliente.connected())
            cliente.disconnect();
        ultimaTentativa = millis() - 10000UL;
    }

  private:
    IrrigadorSettings& settings;
    WiFiClient socket;
    PubSubClient cliente;
    NtpCallback sincronizarNtp = nullptr;
    String idDispositivo;
    String topicoBase;
    uint32_t ultimaTentativa = 0;
    uint32_t ultimaPublicacao = 0;
    uint32_t ultimoDiscovery = 0;
    uint8_t proximoDiscovery = 0;

    static HomeAssistantIrrigador*& instanciaCallback()
    {
        static HomeAssistantIrrigador* instancia = nullptr;
        return instancia;
    }

    static void callbackMqtt(char* topic, uint8_t* payload, unsigned int length)
    {
        if (instanciaCallback())
            instanciaCallback()->receber(topic, payload, length);
    }

    static String escaparJson(String valor)
    {
        valor.replace("\\", "\\\\");
        valor.replace("\"", "\\\"");
        valor.replace("\r", "");
        valor.replace("\n", "\\n");
        return valor;
    }

    void conectar()
    {
        cliente.setServer(settings.dados.hostMqtt, settings.dados.portaMqtt);
        if (idDispositivo.isEmpty())
        {
            char id[24];
            snprintf(id, sizeof(id), "irrigador_%06X", ESP.getChipId());
            idDispositivo = id;
            topicoBase = "irrigador/" + idDispositivo;
        }

        const String disponibilidade = topicoBase + "/availability";
        bool ok = settings.dados.usuarioMqtt[0]
                      ? cliente.connect(idDispositivo.c_str(), settings.dados.usuarioMqtt,
                                        settings.dados.senhaMqtt, disponibilidade.c_str(), 0, true,
                                        "offline")
                      : cliente.connect(idDispositivo.c_str(), disponibilidade.c_str(), 0, true,
                                        "offline");
        if (!ok)
            return;

        cliente.publish(disponibilidade.c_str(), "online", true);
        const String discoveryAntigoReservatorio = "homeassistant/binary_sensor/" + idDispositivo +
                                                   "/tank_water/config";
        cliente.publish(discoveryAntigoReservatorio.c_str(), "", true);
        cliente.subscribe("homeassistant/status");
        cliente.subscribe((topicoBase + "/cmd/ntp_sync").c_str());
        proximoDiscovery = 0;
        ultimaPublicacao = millis() - static_cast<uint32_t>(settings.dados.intervaloMqtt) * 1000UL;
    }

    bool publicarDiscovery(uint8_t indice)
    {
        static const char* chaves[] = {"soil_moisture", "soil_adc", "tank_water", "pump",
                                       "irrigation_fault", "ntp_sync"};
        static const char* componentes[] = {"sensor", "sensor", "sensor", "binary_sensor",
                                            "binary_sensor", "button"};
        static const char* nomes[] = {"Umidade do solo", "ADC do sensor de solo",
                                      "Reservatório", "Bomba", "Falha de irrigação",
                                      "Sincronizar relógio"};
        static const char* templates[] = {"{{ value_json.soil_moisture }}",
                                          "{{ value_json.soil_adc }}",
                                          "{{ value_json.tank_water }}", "{{ value_json.pump }}",
                                          "{{ value_json.irrigation_fault }}"};
        const String availability = topicoBase + "/availability";
        String payload =
            "{\"name\":\"" + String(nomes[indice]) + "\",\"unique_id\":\"" + idDispositivo + "_" +
            chaves[indice] + "\",\"availability_topic\":\"" + availability +
            "\",\"payload_available\":\"online\",\"payload_not_available\":\"offline\"";

        if (indice == 5)
        {
            payload += ",\"command_topic\":\"" + topicoBase +
                       "/cmd/ntp_sync\",\"payload_press\":\"PRESS\"";
        }
        else if (indice < 2)
        {
            payload += ",\"state_topic\":\"" + topicoBase + "/state\",\"value_template\":\"" +
                       templates[indice] + "\"";
            payload += ",\"state_class\":\"measurement\"";
            if (indice == 0)
                payload += ",\"unit_of_measurement\":\"%\",\"icon\":\"mdi:water-percent\"";
            else
                payload += ",\"icon\":\"mdi:chart-bell-curve\"";
        }
        else if (indice == 2)
        {
            payload += ",\"state_topic\":\"" + topicoBase + "/state\",\"value_template\":\"" +
                       templates[indice] + "\",\"icon\":\"mdi:water\"";
        }
        else
        {
            payload += ",\"state_topic\":\"" + topicoBase + "/state\",\"value_template\":\"" +
                       templates[indice] + "\"";
            payload += ",\"payload_on\":\"ON\",\"payload_off\":\"OFF\"";
            if (indice == 3)
                payload += ",\"device_class\":\"running\"";
            else
                payload += ",\"device_class\":\"problem\"";
        }
        payload += ",\"device\":{\"identifiers\":[\"" + idDispositivo +
                   "\"],\"name\":\"Irrigador\",\"manufacturer\":\"Projeto "
                   "Irrigador\",\"model\":\"ESP8266 HW-364A\"}}";
        const String topic = "homeassistant/" + String(componentes[indice]) + "/" + idDispositivo +
                             "/" + chaves[indice] + "/config";
        return cliente.publish(topic.c_str(), payload.c_str(), true);
    }

    void publicarEstado(int adc, int umidade, bool agua, bool bomba, bool falha)
    {
        String payload = "{\"soil_moisture\":" + String(umidade) + ",\"soil_adc\":" + String(adc) +
                         ",\"tank_water\":\"" + (agua ? "Cheio" : "Vazio") + "\",\"pump\":\"" +
                         (bomba ? "ON" : "OFF") + "\",\"irrigation_fault\":\"" +
                         (falha ? "ON" : "OFF") + "\"}";
        cliente.publish((topicoBase + "/state").c_str(), payload.c_str(), true);
    }

    void receber(char* topic, uint8_t* payload, unsigned int length)
    {
        if (String(topic) == "homeassistant/status")
        {
            if (length == 6 && memcmp(payload, "online", 6) == 0)
            {
                proximoDiscovery = 0;
                ultimaPublicacao = millis() -
                                   static_cast<uint32_t>(settings.dados.intervaloMqtt) * 1000UL;
            }
            return;
        }
        if (String(topic) == topicoBase + "/cmd/ntp_sync" && length == 5 &&
            memcmp(payload, "PRESS", 5) == 0 && sincronizarNtp)
            sincronizarNtp();
    }
};

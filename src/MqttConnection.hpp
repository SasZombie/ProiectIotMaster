#pragma once

#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <cstring>

// If for some Rizz-on this is false, this fails hard!!
static_assert(sizeof(char) == sizeof(uint8_t));

struct MqttSettings
{
    uint16_t port = 1883;
    const char *broker = "192.168.1.35";
    const char *user = "";
    const char *password = "";
    const char *clientID = "sasBoard";
    const char *topicStatus = "esp32c6/mini/status";
    const char *topicCmd = "esp32c6/mini/cmd";
    const char *topicState = "esp32c6/mini/state";
};

class MqttConnection
{
private:
    MqttSettings mqttSettings;
    WiFiClient wifiClient;
    PubSubClient mqttClient;

    unsigned long lastMqttRetry = 0;
    unsigned long lastPublish = 0;
    unsigned long uptimeSec = 0;
    bool connected = false;
    bool& toggle;

public:
    MqttConnection(const MqttSettings &setings, bool& gloabToggle) noexcept
        : mqttSettings(setings), mqttClient(wifiClient), toggle(gloabToggle)
    {
        mqttClient.setServer(mqttSettings.broker, mqttSettings.port);
        mqttClient.setCallback([this](char *topic, uint8_t *payload, unsigned int length)
                               { this->onMessage(topic, payload, length); });
        mqttClient.setKeepAlive(30);
    }

    void onMessage(char *topic, uint8_t *payload, unsigned int length) noexcept
    {
        String message;
        message.reserve(length);
        for (unsigned int i = 0; i < length; i++)
        {
            message += static_cast<char>(payload[i]);
        }
        message.trim();

        Serial.printf("MQTT [%s]: %s\n", topic, message.c_str());

        if (String(topic) == mqttSettings.topicCmd)
        {
            if (message == "1")
            {
                toggle = true;
            }else
            {
                toggle = false;
            }
        }
    }

    // Forwarder
    void loop() noexcept
    {
        mqttClient.loop();
    }

    void publish(const uint8_t* payload, size_t len) noexcept
    {
        mqttClient.publish(mqttSettings.topicState, payload, len, false);
    }

    bool ensureConnected(unsigned long mqttRetryMs) noexcept
    {
        if (mqttClient.connected())
        {
            return true;
        }

        const unsigned long now = millis();
        if (now - lastMqttRetry < mqttRetryMs)
        {
            return false;
        }
        lastMqttRetry = now;

        Serial.printf("Connecting to MQTT %s:%u...", mqttSettings.broker, mqttSettings.port);

        if (mqttSettings.user[0] != '\0')
        {
            connected = mqttClient.connect(
                mqttSettings.clientID,
                mqttSettings.user,
                mqttSettings.password,
                mqttSettings.topicStatus,
                1,
                true,
                "offline");
        }
        else
        {
            connected = mqttClient.connect(
                mqttSettings.clientID,
                mqttSettings.topicStatus,
                1,
                true,
                "offline");
        }

        if (connected)
        {
            Serial.println("connected!");
            mqttClient.publish(mqttSettings.topicStatus, "online", true);
            mqttClient.subscribe(mqttSettings.topicCmd, 1);
            return true;
        }

        Serial.printf("failed (rc=%d)\n", mqttClient.state());
        return false;
    }
};

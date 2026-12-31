#pragma once
#include <Arduino.h>
#include <WiFi.h>

bool wifiEnsureConnected(unsigned long timeoutMs) noexcept
{
    if (WiFi.status() == WL_CONNECTED)
    {
        return true;
    }

    WiFi.mode(WIFI_STA);
    WiFi.setHostname("SasEsp32-C6");
    WiFi.setSleep(false);

    static const char *WIFI_SSID = "SasReteaua";
    static const char *WIFI_PASSWORD = "Sasparola";
    
    Serial.printf("Connecting to Wi-Fi SSID: %s", WIFI_SSID);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

    const unsigned long start = millis();
    while (WiFi.status() != WL_CONNECTED && (millis() - start) < timeoutMs)
    {
        delay(500);
        Serial.print('.');
    }
    Serial.println();

    if (WiFi.status() == WL_CONNECTED)
    {
        Serial.println("Wi-Fi connected!");
        Serial.print("IP Address: ");
        Serial.println(WiFi.localIP());
        Serial.print("RSSI: ");
        Serial.print(WiFi.RSSI());
        Serial.println(" dBm");
        return true;
    }

    Serial.println("Wi-Fi connection timed out.");

    return false;
}
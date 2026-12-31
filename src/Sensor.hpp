#pragma once

#include <DHT.h>
#include <optional>
#include <cmath>

class Sensor
{
private:
    bool init = false;
    uint8_t pin;
    DHT dht;

public:
    explicit Sensor(uint8_t connectedPin) noexcept
        : pin(connectedPin), dht(pin, DHT11)
    {}

    void begin() noexcept
    {
        if(init) [[unlikely]]
        {
            return;
        }
        dht.begin();
        Serial.printf("DHT11 ready on pin %u\n", pin);

        init = true;
    }
    [[nodiscard]]std::optional<std::tuple<float, float, float>> getStats() noexcept
    {
        if(!init) [[unlikely]]
        {
            Serial.print("Warning! Getting the stats of an unininitilised variable. Call begin() first!");
            return std::nullopt;
        }
        const float temperature = dht.readTemperature();
        const float humidity = dht.readHumidity();
        
        if (std::isnan(humidity) || std::isnan(temperature))
        {
            Serial.println("Warning! Failed to read from DHT11");
            return std::nullopt;
        }
        const float heatIndex = dht.computeHeatIndex(temperature, humidity, false);

        return std::make_tuple(temperature, humidity, heatIndex);
    }
};

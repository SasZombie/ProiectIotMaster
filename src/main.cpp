#include <vector>

#include "Sensor.hpp"
#include "WifiConnection.hpp"
#include "MqttConnection.hpp"
#include "ByteWritter.hpp"
#include "Model.hpp"

enum struct ReadStatus : uint8_t
{
  OK,
  WARNING,
  FAIL
};

static unsigned long lastReadMs = 0;
static constexpr unsigned long MQTT_RETRY_MS = 5000;
static constexpr unsigned long READ_INTERVAL_MS = 2000;
static constexpr unsigned long PUBLISH_INTERVAL_MS = 10000;

static std::vector<Sensor> sensors{
    Sensor{4}};

static bool trueReadings = true;
static MqttSettings settings;
static MqttConnection mqttConnection{settings, trueReadings};

void setup()
{
  Serial.begin(115200);

  unsigned long start = millis();
  while (!Serial && (millis() - start) < 3000)
  {
    delay(10);
  }

  if (ensureConnected(READ_INTERVAL_MS))
  {
    mqttConnection.ensureConnected(MQTT_RETRY_MS);
  }

  for (auto &s : sensors)
  {
    s.begin();
  }
}

void loop()
{
  unsigned long now = millis();
  if (now - lastReadMs < READ_INTERVAL_MS)
  {
    return;
  }
  lastReadMs = now;

  for (auto &sensor : sensors)
  {
    const auto &val = sensor.getStats();

    if (!val.has_value())
    {
      return;
    }

    float temperature, humidity, heatIndex;
    if (trueReadings)
    {
      std::tie(temperature, humidity, heatIndex) = val.value();
    }
    else
    {
      temperature = -18.f;
      humidity = 82.f;
      heatIndex = 0.f;
    }

    const auto &sampleEvaluated = evaluate_sample(temperature, humidity);

    //  Serial.printf("T=%.2f H=%.2f dT=%.2f std=%.2f score=%.4f streak=%d STATUS:%s\n",
    //             temp, humidity, dtemp, rstd, score, anomaly_streak,
    //             alert ? "DEFROST_OR_ANOMALY" : "OK");

    Serial.printf("Humidity: %.1f%% | Temp: %.1f C | Heat Index: %.1f C\n",
                  humidity, temperature, heatIndex);
    if (!ensureConnected(READ_INTERVAL_MS))
    {
      return;
    }

    if (mqttConnection.ensureConnected(5000))
    {
      mqttConnection.loop();

      uint8_t buffer[128];
      ByteWriter w{buffer, sizeof(buffer)};

      if (sampleEvaluated.has_value())
      {
        w.writeU8(static_cast<uint8_t>(ReadStatus::WARNING));
        w.writeFloat(temperature);
        w.writeFloat(humidity);
        w.writeFloat(heatIndex);
        w.writeU8(1);
        w.writeStrU8(sampleEvaluated.value());
      }
      else
      {
        w.writeU8(static_cast<uint8_t>(ReadStatus::OK));
        w.writeFloat(temperature);
        w.writeFloat(humidity);
        w.writeFloat(heatIndex);
        w.writeU8(0);
      }

      for (size_t i = 0; i < w.pos; ++i)
      {
        Serial.print((char)buffer[i]);
      }
      mqttConnection.publish(buffer, w.pos);
      Serial.printf("Published to %s\n", "Any Message I want");
    }
  }
}
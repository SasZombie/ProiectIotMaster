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

static std::vector<const char *> messagesToSend;
static bool trueReadings = true;
static MqttSettings settings;
static MqttConnection mqttConnection{settings, trueReadings};

void setup()
{
  Serial.begin(115200);

  messagesToSend.reserve(sensors.size());

  unsigned long start = millis();
  while (!Serial && (millis() - start) < 3000)
  {
    delay(10);
  }

  if (wifiEnsureConnected(READ_INTERVAL_MS))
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
  float temperature = 0, humidity = 0, heatIndex = 0;

  unsigned long now = millis();
  if (now - lastReadMs < READ_INTERVAL_MS)
  {
    return;
  }
  lastReadMs = now;
  messagesToSend.clear();

  size_t okStatusCount = 0;
  size_t warnStatusCount = 0;
  for (auto &sensor : sensors)
  {
    const auto &val = sensor.getStats();

    if (!val.has_value())
    {
      messagesToSend.push_back("SensorBroken");
      continue;
    }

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

    Serial.printf("Humidity: %.1f%% | Temp: %.1f C | Heat Index: %.1f C\n",
                  humidity, temperature, heatIndex);

    // No value --> Ok!
    // I cannot have expected in this env
    const auto &sampleEvaluated = evaluate_sample(temperature, humidity);

    if (sampleEvaluated.has_value())
    {
      messagesToSend.push_back(sampleEvaluated.value());
      ++warnStatusCount;
    }
    else
    {
      ++okStatusCount;
    }
  }

  if (!wifiEnsureConnected(READ_INTERVAL_MS))
  {
    return;
  }

  if (mqttConnection.ensureConnected(5000))
  {
    mqttConnection.loop();

    uint8_t buffer[128];
    ByteWriter w{buffer, sizeof(buffer)};

    //Future work, not to do, cuz I am not gonna do it
    //This has only 1 sensor so there isnt much point
    //In doing a big arhitecture where I can find
    //The best sample. So this will sufice for now
    if (warnStatusCount > okStatusCount)
    {
      w.writeU8(static_cast<uint8_t>(ReadStatus::WARNING));
      w.writeFloat(temperature);
      w.writeFloat(humidity);
      w.writeFloat(heatIndex);
      w.writeU8(messagesToSend.size());
      for (const char *msg : messagesToSend)
      {
        w.writeStrU8(msg);
      }
    }
    else
    {
      w.writeU8(static_cast<uint8_t>(ReadStatus::OK));
      w.writeFloat(temperature);
      w.writeFloat(humidity);
      w.writeFloat(heatIndex);
      w.writeU8(messagesToSend.size());
      for (const char *msg : messagesToSend)
      {
        w.writeStrU8(msg);
      }
    }

    for (size_t i = 0; i < w.pos; ++i)
    {
      Serial.print((char)buffer[i]);
    }
    mqttConnection.publish(buffer, w.pos);
    Serial.printf("Published to %s\n", "Any Message I want");
  }
}

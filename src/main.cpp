#include "Sensor.hpp"
#include "WifiConnection.hpp"
#include "MqttConnection.hpp"
#include "ByteWritter.hpp"
#include "Model.hpp"

#include <vector>

static unsigned long lastReadMs = 0;
static constexpr unsigned long MQTT_RETRY_MS = 5000;
static constexpr unsigned long READ_INTERVAL_MS = 2000;
static constexpr unsigned long PUBLISH_INTERVAL_MS = 10000;

static std::vector<Sensor> sensors{
    Sensor{4}};

static MqttSettings settings;
static MqttConnection mqttConnection{settings};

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

static unsigned long lastMqttRetry = 0;
static unsigned long lastPublish = 0;
static unsigned long uptimeSec = 0;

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
    const auto &[temperature, humidity, heatIndex] = val.value();
    evaluate_sample(temperature, humidity);
    return;
    
    Serial.printf("Humidity: %.1f%% | Temp: %.1f C | Heat Index: %.1f C\n",
                  humidity, temperature, heatIndex);
    if (!ensureConnected(READ_INTERVAL_MS))
    {
      return;
    }

    if (mqttConnection.ensureConnected(5000))
    {
      mqttConnection.loop();

      // If for some Rizz-on this is false, this fails hard!!
      static_assert(sizeof(char) == sizeof(uint8_t));

      const char *test1 = "Message test";
      const char *test2 = "Message test 2";

      // TODO: ATM there is no status update
      uint8_t buffer[128];
      ByteWriter w{buffer, sizeof(buffer)};

      w.writeU8(1);
      w.writeFloat(temperature);
      w.writeFloat(humidity);
      w.writeFloat(heatIndex);
      w.writeU8(2);
      w.writeStrU8(test1);
      w.writeStrU8(test2);

      for (size_t i = 0; i < w.pos; ++i)
      {
        Serial.print((char)buffer[i]);
      }
      mqttConnection.publish(buffer, w.pos);
      Serial.printf("Published to %s\n", "Any Message I want");
    }
  }
}
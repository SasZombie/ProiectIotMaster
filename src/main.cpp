#include "Sensor.hpp"
#include <vector>

static unsigned long lastReadMs = 0;
static constexpr unsigned long READ_INTERVAL_MS = 2000;

std::vector<Sensor> sensors{
    Sensor{4}};

void setup()
{
  Serial.begin(115200);

  unsigned long start = millis();
  while (!Serial && (millis() - start) < 3000)
  {
    delay(10);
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
  const auto &val = sensors[0].getStats();

  if (!val.has_value())
  {
    return;
  }
  const auto &[temperature, humidity, heatIndex] = val.value();

  Serial.printf("Humidity: %.1f%% | Temp: %.1f C | Heat Index: %.1f C\n",
                humidity, temperature, heatIndex);
}
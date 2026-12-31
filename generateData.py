import csv
import numpy as np

rng = np.random.default_rng(42)

STEPS = 2000  # e.g., 1 step per minute (~33 hours)
t = np.arange(STEPS, dtype=float)

# Normal freezer cycling around -18 C with compressor sawtooth + noise
temp = -18.0 + 1.2 * np.sin(2 * np.pi * t / 45.0) + rng.normal(0.0, 0.25, STEPS)
humidity = np.clip(82.0 + 3.0 * np.cos(2 * np.pi * t / 45.0) + rng.normal(0.0, 1.5, STEPS), 40.0, 99.0)
label = np.zeros(STEPS, dtype=int)  # 0 = normal, 1 = defrosting / warming

# Inject defrost / warming events (food starting to defrost)
events = [
    (350, 440, 19.0),    # bounded defrost ramp up to ~+1 C
    (1100, 1260, 22.0),  # longer warming / door-left-open event
    (1680, 1760, 15.0),  # partial defrost
]
for start, end, rise in events:
    ramp = np.linspace(0.0, 1.0, end - start)
    # Smooth rise then slow recovery
    profile = np.sin(np.pi * ramp) ** 0.7
    temp[start:end] += rise * profile
    humidity[start:end] = np.clip(humidity[start:end] - 12.0 * profile + rng.normal(0.0, 2.0, end - start), 30.0, 99.0)
    label[start:end] = 1

# Optional placeholder heatIndex column to match (temperature, humidity, heatIndex)
heat_index = temp.copy()

# Features useful for unsupervised anomaly detection (no labels used during training)
dtemp = np.gradient(temp)
rolling_std = np.array([
    temp[max(0, i - 10):i + 1].std() for i in range(STEPS)
])

dataset = np.column_stack([t, temp, humidity, heat_index, dtemp, rolling_std, label])

with open("freezer_dummy_data.csv", "w", newline="") as f:
    writer = csv.writer(f)
    writer.writerow(["step", "temperature", "humidity", "heatIndex", "dtemp", "rolling_std", "is_defrost_label"])
    writer.writerows(dataset)

print(f"Saved {STEPS} rows to freezer_dummy_data.csv (defrost/warming rows: {label.sum()})")
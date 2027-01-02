import csv
import numpy as np

rng = np.random.default_rng(42)

STEPS = 2000  # 1 step per minute, aprox 33 h
t = np.arange(STEPS, dtype=float)

# -18 is normal + noise
temp = -18.0 + 1.2 * np.sin(2 * np.pi * t / 45.0) + rng.normal(0.0, 0.25, STEPS)
humidity = np.clip(82.0 + 3.0 * np.cos(2 * np.pi * t / 45.0) + rng.normal(0.0, 1.5, STEPS), 40.0, 99.0)
label = np.zeros(STEPS, dtype=int)  

events = [
    (350, 440, 19.0),    
    (1100, 1260, 22.0),  
    (1680, 1760, 15.0),  
]
for start, end, rise in events:
    ramp = np.linspace(0.0, 1.0, end - start)
    profile = np.sin(np.pi * ramp) ** 0.7
    temp[start:end] += rise * profile
    humidity[start:end] = np.clip(humidity[start:end] - 12.0 * profile + rng.normal(0.0, 2.0, end - start), 30.0, 99.0)
    label[start:end] = 1

heat_index = temp.copy()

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

import csv
import emlearn
import numpy as np
from sklearn.mixture import GaussianMixture

rows = []
with open("freezer_dummy_data.csv", newline="") as f:
    for r in csv.DictReader(f):
        rows.append([
            float(r["temperature"]),
            float(r["humidity"]),
            float(r["dtemp"]),
            float(r["rolling_std"]),
            int(float(r["is_defrost_label"])),
        ])

data = np.array(rows)
X = data[:, :4]
y_eval = data[:, 4].astype(int)
X_normal = X[y_eval == 0]

gmm = GaussianMixture(n_components=2, covariance_type="diag", random_state=42)
gmm.fit(X_normal)

nll_normal = -gmm.score_samples(X_normal)
threshold = float(np.percentile(nll_normal, 99))
print(f"GMM 99th-percentile NLL threshold: {threshold:.4f}")

cmodel = emlearn.convert(gmm, method="inline", dtype="float")
cmodel.save(file="freezer_gmm.h", name="freezer_gmm")
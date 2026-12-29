#include <Arduino.h>
#include "freezer_model.h"

static const int ROLL_WIN = 11;        // Matches causal_rolling_std(..., window=11)
static const int STUCK_LIMIT = 15;     // Consecutive identical readings -> hardware fault

static float temp_hist[ROLL_WIN];
static int hist_count = 0;
static int hist_idx = 0;

static bool has_prev_temp = false;
static float prev_temp = 0.0f;
static float prev_hum = 0.0f;
static int stuck_count = 0;
static int anomaly_streak = 0;

static float expected_path_length(float n) {
  if (n <= 1.0f) return 0.0f;
  if (n == 2.0f) return 1.0f;
  const float euler_gamma = 0.5772156649f;
  return 2.0f * (logf(n - 1.0f) + euler_gamma) - (2.0f * (n - 1.0f) / n);
}

static float score_isolation_forest(const float x[IF_N_FEATURES]) {
  double sum_depth = 0.0;
  for (int t = 0; t < IF_N_TREES; ++t) {
    const IFTree& tree = IF_TREES[t];
    int32_t idx = 0;
    int32_t depth = 0;
    while (idx >= 0 && idx < tree.n_nodes) {
      const IFNode& node = tree.nodes[idx];
      if (node.left < 0 && node.right < 0) {
        sum_depth += (double)depth + (double)expected_path_length((float)node.n_samples);
        break;
      }
      int32_t f = node.feature;
      idx = (x[f] <= node.threshold) ? node.left : node.right;
      depth++;
    }
  }
  const double mean_depth = sum_depth / (double)IF_N_TREES;
  const double c_n = (double)expected_path_length((float)IF_MAX_SAMPLES);
  const double score_samples = -pow(2.0, -mean_depth / c_n);
  const double decision_fn = score_samples - (double)IF_OFFSET;
  return (float)(-decision_fn);
}

static float push_and_std(float temp) {
  temp_hist[hist_idx] = temp;
  hist_idx = (hist_idx + 1) % ROLL_WIN;
  if (hist_count < ROLL_WIN) hist_count++;

  float mean = 0.0f;
  for (int i = 0; i < hist_count; ++i) mean += temp_hist[i];
  mean /= (float)hist_count;

  float var = 0.0f;
  for (int i = 0; i < hist_count; ++i) {
    float d = temp_hist[i] - mean;
    var += d * d;
  }
  return sqrtf(var / (float)hist_count);
}

void evaluate_sample(float temp, float humidity) {

  float dtemp = has_prev_temp ? (temp - prev_temp) : 0.0f;
  prev_temp = temp;
  prev_hum = humidity;
  has_prev_temp = true;

  float rstd = push_and_std(temp);
  float x[4] = {temp, humidity, dtemp, rstd};

  float score = score_isolation_forest(x);
  bool raw_anom = (score > IF_ANOMALY_THRESHOLD);
  anomaly_streak = raw_anom ? (anomaly_streak + 1) : 0;
  bool alert = (anomaly_streak >= IF_STREAK_LEN);

  Serial.printf("T=%.2f H=%.2f dT=%.2f std=%.2f score=%.4f streak=%d STATUS:%s\n",
                temp, humidity, dtemp, rstd, score, anomaly_streak,
                alert ? "DEFROST_OR_ANOMALY" : "OK");
}
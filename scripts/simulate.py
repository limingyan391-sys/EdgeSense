#!/usr/bin/env python3
"""
EdgeSense Demo Visualization Script

Simulates the sensor data pipeline and plots:
  1. Raw IMU accelerometer data
  2. Sliding window energy distribution
  3. Classification results over time

Usage: python scripts/simulate.py
"""

import numpy as np
import matplotlib.pyplot as plt

# Parameters
SENSOR_RATE = 6600  # Hz
WINDOW_SIZE = 128
NUM_CLASSES = 6
TOTAL_FRAMES = 6600 * 10  # 10 seconds of data

CLASS_LABELS = [
    "walking", "running", "stairs_up",
    "stairs_down", "standing", "cycling"
]


def simulate_sensor_data(n_frames):
    \"\"\"Generate synthetic sensor data similar to EdgeSense sensor_fusion.\"\"\"
    t = np.arange(n_frames) / SENSOR_RATE
    # Walking gait signal: ~1.8 Hz + harmonics + noise
    accel_z = (1.0
               + 0.8 * np.sin(2 * np.pi * 1.8 * t)
               + 0.3 * np.sin(2 * np.pi * 3.6 * t)
               + 0.4 * np.random.randn(n_frames) * 0.2)
    accel_x = np.random.randn(n_frames) * 0.05
    accel_y = np.random.randn(n_frames) * 0.05
    gyro = np.random.randn(n_frames, 3) * 5
    pressure = 1013.25 + np.sin(2 * np.pi * 0.2 * t) * 2.0
    audio = np.random.randn(n_frames) * 0.02

    return {
        "time": t,
        "accel": np.column_stack([accel_x, accel_y, accel_z]),
        "gyro": gyro,
        "pressure": pressure,
        "audio": audio,
    }


def simulate_inference(data):
    \"\"\"Simulate inference engine with softmax-like classification.\"\"\"
    n = len(data["time"])
    n_windows = n // WINDOW_SIZE
    results = []

    for i in range(n_windows):
        start = i * WINDOW_SIZE
        end = start + WINDOW_SIZE
        accel_window = data["accel"][start:end]

        # Simple energy-based feature
        energy = np.sum(accel_window ** 2) / WINDOW_SIZE

        # Map energy to class probabilities
        scores = np.random.randn(NUM_CLASSES) * 0.3
        if energy > 1.5:
            scores[1] += 2.0   # running
        elif energy > 0.8:
            scores[0] += 2.0   # walking
        elif energy > 0.4:
            scores[2] += 1.5   # stairs_up
            scores[3] += 1.5   # stairs_down
        else:
            scores[4] += 2.0   # standing

        # Softmax
        scores -= scores.max()
        probs = np.exp(scores) / np.exp(scores).sum()

        label = np.argmax(probs)
        confidence = probs[label]

        results.append({
            "time": data["time"][start],
            "label": label,
            "confidence": confidence,
            "probs": probs,
        })

    return results


def plot_results(data, results):
    \"\"\"Generate visualization dashboard.\"\"\"
    fig, axes = plt.subplots(4, 1, figsize=(12, 10), sharex=True)
    fig.suptitle("EdgeSense — Multi-Sensor Edge Inference Demo", fontsize=14)

    # 1. Raw accelerometer (first 2 seconds)
    t = data["time"]
    ax1 = axes[0]
    ax1.plot(t[:SENSOR_RATE * 2], data["accel"][:SENSOR_RATE * 2, 2],
             label="Accel Z (g)", alpha=0.8)
    ax1.plot(t[:SENSOR_RATE * 2], data["accel"][:SENSOR_RATE * 2, 0],
             label="Accel X (g)", alpha=0.4)
    ax1.set_ylabel("Acceleration (g)")
    ax1.set_title("Raw IMU Data (first 2s)")
    ax1.legend(loc="upper right")
    ax1.grid(alpha=0.3)

    # 2. Pressure altitude change
    ax2 = axes[1]
    ax2.plot(t, data["pressure"], color="orange")
    ax2.set_ylabel("Pressure (hPa)")
    ax2.set_title("Barometric Pressure (200 Hz)")
    ax2.grid(alpha=0.3)

    # 3. Classification result over time
    ax3 = axes[2]
    infer_times = [r["time"] for r in results]
    infer_labels = [r["label"] for r in results]
    infer_conf = [r["confidence"] for r in results]

    ax3.scatter(infer_times, infer_labels,
                c=infer_conf, cmap="RdYlGn", s=60, vmin=0.4, vmax=1.0)
    ax3.set_yticks(range(NUM_CLASSES))
    ax3.set_yticklabels(CLASS_LABELS)
    ax3.set_ylabel("Classification")
    ax3.set_title("Inference Results (color = confidence)")
    ax3.grid(alpha=0.3)

    # 4. Confidence timeline
    ax4 = axes[3]
    ax4.plot(infer_times, infer_conf, "b-o", markersize=4)
    ax4.axhline(y=0.6, color="r", linestyle="--", alpha=0.5, label="threshold")
    ax4.set_xlabel("Time (s)")
    ax4.set_ylabel("Confidence")
    ax4.set_title("Confidence Over Time")
    ax4.legend()
    ax4.grid(alpha=0.3)
    ax4.set_ylim(0, 1.05)

    plt.tight_layout()
    plt.savefig("edge_sense_demo.png", dpi=150)
    print("Saved edge_sense_demo.png")
    plt.show()


def print_summary(results):
    \"\"\"Print classification summary table.\"\"\"
    print("\n=== Classification Summary ===")
    print(f"{'Time(s)':<10} {'Label':<14} {'Confidence':<12} {'Top-3 Scores'}")
    print("-" * 70)
    for r in results[::10]:  # every 10th result
        top3 = np.argsort(r["probs"])[-3:][::-1]
        top3_str = " / ".join(
            [f"{CLASS_LABELS[i]}:{r['probs'][i]:.2f}" for i in top3]
        )
        print(f"{r['time']:<10.2f} {CLASS_LABELS[r['label']]:<14} "
              f"{r['confidence']:<8.2%}    {top3_str}")

    avg_conf = np.mean([r["confidence"] for r in results])
    print(f"\nAverage confidence: {avg_conf:.2%}")
    print(f"Total inferences:   {len(results)}")


if __name__ == "__main__":
    print("=== EdgeSense Demo Simulation ===")
    print(f"Generating {TOTAL_FRAMES} frames @ {SENSOR_RATE} Hz "
          f"({TOTAL_FRAMES / SENSOR_RATE:.1f}s)...")
    data = simulate_sensor_data(TOTAL_FRAMES)
    print("Running inference pipeline...")
    results = simulate_inference(data)
    print_summary(results)
    plot_results(data, results)

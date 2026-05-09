import pandas as pd
import matplotlib.pyplot as plt
import os

BASE = r"C:\Users\juand\Documents\septimo semestre\control\prop_final"
OUT = os.path.join(BASE, "graficas")

def plot_funcional(fname, label):
    df = pd.read_csv(os.path.join(BASE, fname))
    fig, (ax1, ax2) = plt.subplots(2, 1, figsize=(12, 7), sharex=True)

    ax1.plot(df.time_s, df.setpoint_deg, "k--", label="Setpoint", linewidth=1)
    ax1.plot(df.time_s, df.angle_deg, "b-", label="Angle", linewidth=0.8)
    ax1.set_ylabel("Angle (deg)")
    ax1.legend(loc="best")
    ax1.grid(True, alpha=0.3)
    ax1.set_title(f"{label} — Angle vs Time")

    ax2.plot(df.time_s, df.pwm, "r-", label="PWM", linewidth=0.8)
    ax2.set_xlabel("Time (s)")
    ax2.set_ylabel("PWM (µs)")
    ax2.legend(loc="best")
    ax2.grid(True, alpha=0.3)
    ax2.set_title(f"{label} — PWM vs Time")

    plt.tight_layout()
    out = os.path.join(OUT, fname.replace(".csv", ".png"))
    plt.savefig(out, dpi=150)
    plt.close()
    print(f"  Saved: {out}")

def plot_openloop(fname):
    df = pd.read_csv(os.path.join(BASE, fname))
    fig, (ax1, ax2) = plt.subplots(2, 1, figsize=(12, 7), sharex=True)

    ax1.plot(df.time_s, df.angle_deg, "b-", label="Angle", linewidth=0.8)
    ax1.set_ylabel("Angle (deg)")
    ax1.legend(loc="best")
    ax1.grid(True, alpha=0.3)
    ax1.set_title("Open Loop — Angle vs Time")

    ax2.step(df.time_s, df.pwm, "r-", where="post", label="PWM", linewidth=1)
    ax2.set_xlabel("Time (s)")
    ax2.set_ylabel("PWM (µs)")
    ax2.legend(loc="best")
    ax2.grid(True, alpha=0.3)
    ax2.set_title("Open Loop — PWM Steps vs Time")

    plt.tight_layout()
    out = os.path.join(OUT, fname.replace(".csv", ".png"))
    plt.savefig(out, dpi=150)
    plt.close()
    print(f"  Saved: {out}")

print("Generating plots...")
plot_funcional("funcional1_pid.csv", "Funcional 1")
plot_funcional("funcional2_pid.csv", "Funcional 2")
plot_openloop("funcional_mallaAbierta.csv")
print("Done.")

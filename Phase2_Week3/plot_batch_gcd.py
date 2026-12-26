# Ve do thi thoi gian Batch GCD so voi tinh GCD tung cap (doc tu batch_gcd_bench.csv)
# - hinh trai : thoi gian theo so khoa N, ca 2 truc deu la thang log
# - hinh phai : Batch GCD nhanh hon bao nhieu lan
# chay: python plot_batch_gcd.py [file.csv] [file.png]   (dung trong folder Phase2_Week3)

import csv
import math
import sys
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

csv_path = sys.argv[1] if len(sys.argv) > 1 else "batch_gcd_bench.csv"
png_path = sys.argv[2] if len(sys.argv) > 2 else "batch_gcd_scaling.png"

# 1. doc CSV: dong bat dau bang # la thong tin may do, gia tri NA la khong do
with open(csv_path, encoding="utf-8") as f:
    lines = f.read().splitlines()
info = dict(l[2:].split(": ", 1) for l in lines if l.startswith("# ") and ": " in l)
rows = list(csv.DictReader(l for l in lines if l and not l.startswith("#")))


def column(name):
    """Cac cap (N, gia tri) cua 1 cot, bo qua NA."""
    return [(int(r["n_keys"]), float(r[name])) for r in rows if r[name] != "NA"]


def slope(points):
    """Do doc tren do thi log-log (binh phuong toi thieu): thoi gian ~ N^slope."""
    xs = [math.log(n) for n, _ in points]
    ys = [math.log(t) for _, t in points]
    mx, my = sum(xs) / len(xs), sum(ys) / len(ys)
    return sum((x - mx) * (y - my) for x, y in zip(xs, ys)) / sum((x - mx) ** 2 for x in xs)


def time_text(ms):
    return "%.2f s" % (ms / 1000) if ms >= 1000 else "%.0f ms" % ms


BLUE, ORANGE, AQUA = "#257de0", "#f47230", "#00b894"
INK, GRAY = "#191919", "#666666"

fig, (left, right) = plt.subplots(1, 2, figsize=(13, 5.6))

# 2. hinh trai: thoi gian
series = [("euclid_ms", "Từng cặp, Euclid", BLUE, "o"),
          ("branchless_ms", "Từng cặp, bỏ rẽ nhánh", ORANGE, "s"),
          ("batch_total_ms", "Batch GCD", AQUA, "^")]
for name, label, color, marker in series:
    pts = column(name)
    k = slope(pts)
    left.plot(*zip(*pts), color=color, marker=marker, linewidth=2, markersize=7,
              label="%s (~ N^%.2f)" % (label, k))
    n, t = pts[-1]
    left.annotate("%s\nN = %d" % (time_text(t), n), (n, t), textcoords="offset points",
                  xytext=(9, -4), color=INK, fontsize=9, va="center")
    print("%-22s do doc log-log %.2f, N = %d: %s" % (name, k, n, time_text(t)))
left.set_xscale("log", base=2)
left.set_yscale("log")
left.set_xlim(right=2 ** 16.4)
left.set_ylabel("Thời gian (ms, thang log)")
left.set_title("Thời gian tìm khóa yếu theo số khóa", color=INK)
left.legend(loc="upper left", frameon=False)

# 3. hinh phai: ty le tang toc
for name, label, color, marker in [("speedup_vs_euclid", "So với Euclid từng cặp", BLUE, "o"),
                                   ("speedup_vs_branchless", "So với bỏ rẽ nhánh từng cặp", ORANGE, "s")]:
    pts = column(name)
    right.plot(*zip(*pts), color=color, marker=marker, linewidth=2, markersize=7, label=label)
    n, s = pts[-1]
    right.annotate("%.1f lần\nN = %d" % (s, n), (n, s), textcoords="offset points",
                   xytext=(9, 0), color=INK, fontsize=9, va="center")
    print("%-22s N = %d: %.1f lan" % (name, n, s))
right.set_xscale("log", base=2)
right.set_xlim(right=2 ** 15.2)
right.set_ylim(bottom=0)
right.set_ylabel("Số lần nhanh hơn")
right.set_title("Batch GCD nhanh hơn bao nhiêu lần", color=INK)
right.legend(loc="upper left", frameon=False)

for ax in (left, right):
    ticks = [2 ** k for k in range(8, 16 if ax is left else 15)]
    ax.set_xticks(ticks, [str(t) for t in ticks])
    ax.set_xlabel("Số khóa N")
    ax.grid(color="#e6e6e6", linewidth=0.8)
    ax.set_axisbelow(True)
    ax.spines[["top", "right"]].set_visible(False)
    ax.tick_params(colors=GRAY)

fig.text(0.01, 0.01, "Khóa RSA 64-bit tự sinh, 5%% khóa yếu. Máy đo: %s, %s, %s."
         % (info.get("cpu_model", "?"), info.get("os_arch", "?"), info.get("compiler", "?")),
         color=GRAY, fontsize=8.5)
fig.tight_layout(rect=(0, 0.035, 1, 1))
fig.savefig(png_path, dpi=150)
print("Da luu: " + png_path)

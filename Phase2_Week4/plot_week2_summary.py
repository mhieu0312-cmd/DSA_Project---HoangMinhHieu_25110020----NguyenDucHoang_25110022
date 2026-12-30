# Bieu do tom tat tuan 2 (doc tu CSV cua tuan 2 va tuan 3)
# - hinh trai : thoi gian 5 phien ban GCD, so ngau nhien 64 bit, -O3, may Hieu
# - hinh phai : ty le FLT / Pornin, so voi bai bao
# chay: python plot_week2_summary.py   (dung trong folder Phase2_Week4)

import csv
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

W2 = "../Phase2_Week2/"
UBUNTU = "../Phase2_Week3/ubuntu_wsl2/"
BLUE, ORANGE, GRAY, INK = "#257de0", "#f47230", "#9c9c9c", "#191919"


def read(path):
    with open(path, encoding="utf-8") as f:
        return list(csv.DictReader(f))


def gcd_times(path):
    return {r["algorithm"]: float(r["median_ns"]) for r in read(path)
            if r["bits"] == "64" and r["category"] == "random"}


def flt_ratio(path):
    return next(float(r["ratio_vs_pornin"]) for r in read(path) if r["algorithm"] == "flt_5x51")


fig, (left, right) = plt.subplots(1, 2, figsize=(13, 5.4), gridspec_kw={"width_ratios": [3, 2]})

# 1. hinh trai
names = [("naive", "Dịch từng bit"), ("stein_ctz", "ctz\n(hàm của Hiếu)"), ("ctz", "ctz"),
         ("euclid", "Euclid"), ("branchless", "Bỏ rẽ nhánh")]
for shift, label, color, path in [(-0.2, "Windows, gcc 16.2.0", BLUE, W2 + "gcd_ctz_bench_O3.csv"),
                                  (0.2, "Ubuntu (WSL2), gcc 13.3.0", ORANGE, UBUNTU + "gcd_ctz_bench_O3.csv")]:
    t = gcd_times(path)
    bars = left.bar([i + shift for i in range(len(names))], [t[k] for k, _ in names],
                    width=0.37, color=color, label=label)
    left.bar_label(bars, fmt="%.0f", padding=2, color=INK, fontsize=9)
left.set_xticks(range(len(names)), [n for _, n in names])
left.set_ylabel("Thời gian mỗi lần gọi (ns)")
left.set_title("GCD số ngẫu nhiên 64 bit, -O3 (thấp hơn là nhanh hơn)", color=INK)
left.legend(frameon=False)

# 2. hinh phai. So cua bai bao: Pornin (2020), bang 1: 9175 / 6253 chu ky.
# May Hieu tren Windows: lay tu commit 5f8c87d vi file CSV hien tai la cua may Hoang.
ratios = [("Bài báo", 9175 / 6253, GRAY), ("Máy Hoàng\nWindows", flt_ratio(W2 + "pornin_bench_summary.csv"), BLUE),
          ("Máy Hiếu\nWindows", 1.5415, BLUE), ("Máy Hiếu\nUbuntu", flt_ratio(UBUNTU + "pornin_bench_summary.csv"), ORANGE)]
bars = right.bar([n for n, _, _ in ratios], [v for _, v, _ in ratios], width=0.55, color=[c for _, _, c in ratios])
right.bar_label(bars, fmt="%.2f", padding=2, color=INK)
right.set_ylabel("Thời gian FLT / thời gian Pornin")
right.set_title("Pornin nhanh hơn FLT bao nhiêu lần", color=INK)

for ax in (left, right):
    ax.grid(axis="y", color="#e6e6e6", linewidth=0.8)
    ax.set_axisbelow(True)
    ax.spines[["top", "right"]].set_visible(False)
    ax.tick_params(axis="x", length=0)

fig.text(0.01, 0.01, "Hình trái: máy Hiếu, i5-13450HX, trung vị 9 lượt. Máy Hoàng: i9-12900H.", color="#666666", fontsize=8.5)
fig.tight_layout(rect=(0, 0.035, 1, 1))
fig.savefig("week2_summary.png", dpi=150)
print("FLT / Pornin:", ["%.4f" % v for _, v, _ in ratios])
print("Da luu: week2_summary.png")

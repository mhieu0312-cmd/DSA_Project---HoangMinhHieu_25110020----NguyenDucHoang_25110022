# Ve do thi Lame: so buoc Euclid theo so bit cua b
# - diem Fibonacci lay tu ../Phase2_Week1/lame_verify.csv (ket qua cua lame_verify.c)
# - cap ngau nhien: tu sinh trong file nay de so sanh (trung binh va lon nhat)
# chay: python plot_lame.py  (dung trong folder Phase2_Week2)

import csv
import math
import random
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

PHI = (1 + math.sqrt(5)) / 2

# 1. diem Fibonacci (dung bo 64-bit, da bao gom ca cac cap 32-bit)
fib_bits, fib_steps = [], []
with open("../Phase2_Week1/lame_verify.csv") as f:
    for row in csv.DictReader(f):
        if row["mode"] == "fib64":
            fib_bits.append(int(row["bit_len_b"]))
            fib_steps.append(int(row["steps"]))


def euclid_steps(a, b):
    s = 0
    while b:
        a, b = b, a % b
        s += 1
    return s


# 2. cap ngau nhien: voi moi k bit, lay 2000 cap co b dung k bit, a >= b
random.seed(2026)
rnd_bits, rnd_avg, rnd_max = [], [], []
for k in range(2, 65):
    s = []
    for _ in range(2000):
        b = random.randrange(1 << (k - 1), 1 << k)
        a = random.randrange(b, 1 << k)  # a cung k bit, a >= b
        s.append(euclid_steps(a, b))
    rnd_bits.append(k)
    rnd_avg.append(sum(s) / len(s))
    rnd_max.append(max(s))

# 3. gioi han Lame tinh theo bit: steps <= log_phi(b) + 1, b < 2^k => <= k*log_phi(2) + 1
ks = list(range(1, 65))
bound = [k * math.log(2) / math.log(PHI) + 1 for k in ks]

plt.figure(figsize=(9, 5.5))
plt.plot(ks, bound, "--", color="gray", label="Gioi han Lame: k * log_phi(2) + 1 (~1.44k)")
plt.plot(fib_bits, fib_steps, "o", color="tab:red", markersize=4, label="Cap Fibonacci (F(n+1), F(n))")
plt.plot(rnd_bits, rnd_max, "^", color="tab:orange", markersize=4, label="Ngau nhien - lon nhat (2000 cap)")
plt.plot(rnd_bits, rnd_avg, "s", color="tab:blue", markersize=4, label="Ngau nhien - trung binh (2000 cap)")
plt.axvline(32, color="lightgray", linewidth=1)
plt.text(32.5, 3, "32-bit", color="gray")
plt.xlabel("So bit cua b")
plt.ylabel("So buoc (so lan chia) cua Euclid")
plt.title("So buoc Euclid theo so bit cua input (dinh ly Lame)")
plt.legend()
plt.grid(alpha=0.3)
plt.tight_layout()
plt.savefig("lame_steps_vs_bits.png", dpi=150)

# in vai so de ghi vao bao cao
print("Fibonacci 64-bit: b co %d bit -> %d buoc" % (fib_bits[-1], fib_steps[-1]))
i32 = rnd_bits.index(32)
print("Ngau nhien 32 bit: trung binh %.2f, lon nhat %d" % (rnd_avg[i32], rnd_max[i32]))
print("Ngau nhien 64 bit: trung binh %.2f, lon nhat %d" % (rnd_avg[-1], rnd_max[-1]))
print("Do doc trung binh ngau nhien: %.3f buoc/bit (Fibonacci ~ %.3f)"
      % ((rnd_avg[-1] - rnd_avg[i32]) / 32, math.log(2) / math.log(PHI)))
print("Da luu: lame_steps_vs_bits.png")

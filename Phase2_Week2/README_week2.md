# Phase 2 – Tuần 2: Tái lập Thực nghiệm Pornin (2020) & Tối ưu hóa Binary GCD

**Nhóm thực hiện:**
- **Hoàng Minh Hiếu** – MSSV: `25110020` (`25110020@student.hcmute.edu.vn`)
- **Nguyễn Đức Hoàng** – MSSV: `25110022` (`25110022@student.hcmute.edu.vn`)

---

## 1. Tổng quan Mục tiêu Tuần 2

Thư mục `Phase2_Week2/` thực hiện trọn vẹn **Yêu cầu 4** (đồng thời mở rộng tối ưu vi kiến trúc CTZ/Branchless và trực quan hóa Định lý Lamé nối tiếp Tuần 1) trên nền tảng mã nguồn chuẩn C11 khả chuyển đa nền tảng (Windows MinGW GCC & Ubuntu Linux GCC, không dùng inline assembly chuyên biệt nền tảng):

1. **Tái lập bài báo của Thomas Pornin (2020)** — *"Optimized Binary GCD for Modular Inversion"* (IACR ePrint 2020/972, bản đã hiệu đính theo góp ý của Tim Taubert):
   - Cài đặt số học trường nguyên tố 255-bit $\mathbb{F}_p$ với $p = 2^{255} - 19$ (4 limb `uint64_t`, dùng `__uint128_t` / `__int128_t`, `__builtin_clzll`).
   - Đối chiếu 3 phương pháp nghịch đảo modulo hằng số thời gian (constant-time):
     - **Fermat's Little Theorem (FLT):** $y^{p-2} \bmod p$ qua chuỗi cộng tối ưu Curve25519 (254 phép bình phương + 11 phép nhân), khảo sát cả biểu diễn **4×64-bit** (`flt`) và **5×51-bit lazy-carry** (`flt_5x51`).
     - **Algorithm 1 (`classic_ebgcd`):** Extended Binary GCD hằng số thời gian cổ điển với cố định $2 \cdot 255 - 1 = 509$ bước trên toàn bộ 255-bit.
     - **Algorithm 2 (`pornin_opt`):** Thuật toán tối ưu của Pornin với $k = 31$, chạy **$k - 1 = 30$ bước trong** trên thanh ghi xấp xỉ $2k = 62$-bit (`uint64_t`), nén cặp hệ số cập nhật $(f_0, g_0)$ và $(f_1, g_1)$ bằng độ lệch $(2^{31} - 1)$ qua 17 vòng lặp ngoài ($17 \times 30 = 510 \ge 509$).
   - Mở rộng hàm tổng quát `pornin_modinv_u64()` cho **mọi modulo lẻ 64-bit** (nguyên tố hoặc hợp số, $k = 20 \Rightarrow 2k = 40 < 64$ để kích hoạt cơ chế xấp xỉ thực sự) và kiểm chứng thực nghiệm **Bất đẳng thức Phụ lục A** ($\text{len}(a) + \text{len}(b)$ giảm tối thiểu $k - 1$ bit sau mỗi vòng ngoài chưa kết thúc).
2. **Mở rộng tối ưu hóa Binary GCD 32/64-bit (`ctz` & `branchless`):** Giải thích định lượng nghịch lý hiệu năng từ Tuần 1 (vì sao Binary GCD dịch từng bit chậm hơn Euclid trên dữ liệu ngẫu nhiên) bằng cách bổ sung 2 biến thể dùng lệnh đếm bit 0 cuối (`__builtin_ctz` / `__builtin_ctzll`) và loại bỏ rẽ nhánh (`branchless`), khảo sát qua 3 mức tối ưu hóa trình biên dịch `-O0`, `-O2`, `-O3`.
3. **Trực quan hóa Định lý Lamé:** Đối chiếu số bước chia Euclid thực tế trên dãy Fibonacci 64-bit (từ `Phase2_Week1/lame_verify.csv`) và phân phối ngẫu nhiên theo độ dài bit với đường cận lý thuyết $k \log_\varphi(2) + 1 \approx 1.4404k + 1$.

---

## 2. Phân công & Minh chứng Lịch sử Git

Bảng dưới đây trích xuất trực tiếp từ `git log --stat` của nhánh chính đối với toàn bộ các file trong `Phase2_Week2/`:

| Commit Hash | Tác giả (Email Git) | Danh sách file trong `Phase2_Week2/` (`git log --stat`) | Nội dung đóng góp |
| :---: | :--- | :--- | :--- |
| `b1529a0` | **Hoàng Minh Hiếu**<br>(`mhieu0312-cmd`) | `plot_lame.py`<br>`lame_steps_vs_bits.png` | Thêm script đọc `../Phase2_Week1/lame_verify.csv`, mô phỏng 2.000 cặp/độ dài bit và vẽ đồ thị kiểm chứng cận Lamé. |
| `20a9f47` | **Nguyễn Đức Hoàng**<br>(`25110022@student.hcmute.edu.vn`) | `timer_portable.h`<br>`Makefile` | Xây dựng bộ đo chu kỳ/thời gian đa nền tảng C11 (`rdtsc+lfence`, fallback `QPC` / `clock_gettime`) và `Makefile` chuẩn C11. |
| `c1461f4` | **Nguyễn Đức Hoàng**<br>(`25110022@student.hcmute.edu.vn`) | `pornin_25519.h`<br>`pornin_25519.c` | Cài đặt số học $\mathbb{F}_{2^{255}-19}$ (4 limb `uint64_t`), FLT, Algorithm 1 (509 bước), Algorithm 2 Pornin ($k=31$, 30 bước trong) và `pornin_modinv_u64` ($k=20$). |
| `939819e` | **Nguyễn Đức Hoàng**<br>(`25110022@student.hcmute.edu.vn`) | `Makefile`<br>`pornin_25519.h`<br>`pornin_25519.c`<br>`pornin_test.c`<br>`pornin_proof_verify.csv` | Bổ sung `-D_POSIX_C_SOURCE=200809L`, hàm trace 64-bit, bộ unit test 255-bit & 64-bit hợp số lẻ, kiểm chứng Phụ lục A và sinh CSV tất định (LF). |
| `692f7e0` | **Hoàng Minh Hiếu**<br>(`25110020@student.hcmute.edu.vn`) | `gcd_ctz_bench.c` | Thêm benchmark so sánh 4 biến thể (`euclid`, `naive`, `ctz`, `branchless`) trên 32/64-bit cùng kiểm tra chéo 200.289 cặp. |
| `1535666`<br>`9b0a133`<br>`b431306` | **Hoàng Minh Hiếu**<br>(`25110020@student.hcmute.edu.vn`) | `gcd_ctz_bench_O3.csv`<br>`gcd_ctz_bench_O2.csv`<br>`gcd_ctz_bench_O0.csv` | Đo thực nghiệm và xuất bộ dữ liệu hiệu năng 4 biến thể GCD tại 3 mức cờ biên dịch `-O3`, `-O2`, `-O0`. |
| `55159c9`<br>`5f8c87d`<br>`47d02bf` | **Hoàng Minh Hiếu**<br>(`25110020@student.hcmute.edu.vn`) | `pornin_bench.c`<br>`pornin_bench_summary.csv`<br>`Makefile` | Thêm benchmark theo giao thức Pornin §3, bổ sung biến thể `flt_5x51` (radix-$2^{51}$), xuất số liệu máy Hiếu và thêm target `bench-ctz` vào `Makefile`. |
| `d869b40`<br>`a4646c4` | **Nguyễn Đức Hoàng**<br>(`25110022@student.hcmute.edu.vn`) | `Makefile`<br>`plot_lame.py`<br>`pornin_bench.c`<br>`pornin_bench_summary.csv` | Chuẩn hóa `fe25519_reduce` đầu vào cho `flt_5x51`, in đầy đủ metadata môi trường/TurboBoost, thêm `Agg` backend cho `plot_lame.py`, hợp nhất `Makefile` và xuất CSV chuẩn trên máy Hoàng. |

---

## 3. Hướng dẫn Biên dịch & Tái lập Thực nghiệm (Windows & Ubuntu Linux)

Toàn bộ mã nguồn (`-std=c11 -O3 -Wall -Wextra -D_POSIX_C_SOURCE=200809L`) **được thiết kế chuẩn C11/POSIX tương thích Ubuntu Linux (GCC 13.3.0); đã kiểm chứng thực tế 0 lỗi, 0 cảnh báo trên Windows (MinGW GCC 16.1.0)**.

```bash
cd Phase2_Week2

# 1. Biên dịch toàn bộ các chương trình (pornin_test, pornin_bench, gcd_ctz_bench_O0/O2/O3)
make all

# 2. Chạy kiểm thử đúng đắn & tái tạo file tất định byte-for-byte pornin_proof_verify.csv
make test

# 3. Chạy benchmark nghịch đảo modulo 255-bit theo giao thức Pornin (2020) §3 -> pornin_bench_summary.csv
make bench

# 4. Chạy benchmark 4 biến thể GCD (Euclid / Naive / CTZ / Branchless) ở cả -O0, -O2, -O3
make bench-ctz

# 5. Tái tạo biểu đồ kiểm chứng Định lý Lamé (an toàn trên cả server Ubuntu không có GUI nhờ backend Agg)
python3 plot_lame.py   # (hoặc `python plot_lame.py` trên Windows)

# 6. Dọn file biên dịch (.o, thực thi) — KHÔNG xóa bất kỳ file .csv hay .png nào
make clean
```

---

## 4. Kết quả Thực nghiệm & Đối chiếu Học thuật

### 4a. Kiểm chứng Độ chính xác & Bất đẳng thức Phụ lục A (`pornin_test.c`)

> **Cấu hình thực thi kiểm chứng:**
> - **Phần cứng / OS:** `12th Gen Intel(R) Core(TM) i9-12900H (14C/20T)`, `Windows x86_64` *(mã nguồn được thiết kế chuẩn C11/POSIX tương thích Ubuntu Linux (GCC 13.3.0); đã kiểm chứng thực tế 0 lỗi, 0 cảnh báo trên Windows (MinGW GCC 16.1.0). CSV không chứa thời gian chạy và ghi ở chế độ nhị phân LF nên được thiết kế để tái sinh trùng byte-for-byte trên Linux)*
> - **Trình biên dịch & Cờ:** `gcc 16.1.0` | `-std=c11 -O3 -Wall -Wextra -D_POSIX_C_SOURCE=200809L`
> - **File xuất tất định:** `pornin_proof_verify.csv` (`507` dòng = `1` header + `506` dòng dữ liệu, thuần LF `\n`, không chứa thời gian chạy, SHA-256: `90945D23DEBF330396EA0CC879EBCE0DBCEBDD259C5B14B93071141A9BF2BD17`)

| Hạng mục kiểm chứng | Quy mô mẫu | Điều kiện kiểm tra | Kết quả |
| :--- | :---: | :--- | :---: |
| Vector cố định $\mathbb{F}_{2^{255}-19}$ | 10 mẫu | `{0, 1, 2, 3, 19, p-2, p-1, 2^128, 2^254 (worst-case), p}`: `flt == classic == pornin == trace`, $(x \cdot y) \bmod p = 1$ | **10 / 10 PASS** |
| Đối chiếu ngẫu nhiên $\mathbb{F}_{2^{255}-19}$ | 10.000 mẫu | `xorshift64*` (`seed = 20261222`): khớp tuyệt đối cả 3 thuật toán & $(x \cdot y) \bmod p = 1$ | **10.000 / 10.000 PASS** |
| Modulo lẻ 64-bit tổng quát ($k=20$) | 12.034 mẫu | 6 modulo biên không hợp lệ (`0, 1, chẵn`) + 12.028 mẫu trên `3, 15, 10^9+7, (10^9+7)(10^9+9), 2^64-59, 2^64-1` (9.404 khả nghịch, 2.624 không khả nghịch trả về `0`) | **12.034 / 12.034 PASS** |
| Phụ lục A trên toàn bộ mẫu 255-bit ($k=31$) | 170.136 outer steps | Mọi vòng ngoài chưa kết thúc ($a_{\text{after}} > 0$, gồm 115.014 bước) phải giảm $\Delta(\text{len}(a)+\text{len}(b)) \ge k - 1 = 30$ bit | **0 vi phạm** (`min = 30` bit) |
| Phụ lục A trên toàn bộ mẫu 64-bit ($k=20$) | 78.631 outer steps | Mọi vòng ngoài chưa kết thúc ($a_{\text{after}} > 0$, gồm 28.313 bước) phải giảm $\Delta(\text{len}(a)+\text{len}(b)) \ge k - 1 = 19$ bit | **0 vi phạm** (`min = 19` bit) |
| Thống kê trực tiếp `pornin_proof_verify.csv` | 506 dòng dữ liệu | **255-bit** (24 ca × 17 vòng = 408 dòng; 274 vòng active chưa kết thúc): giảm **`[30, 53]` bit/vòng**.<br>**64-bit** (14 ca × 7 vòng = 98 dòng; 62 vòng active chưa kết thúc): giảm **`[19, 33]` bit/vòng**. | **0 / 506 dòng vi phạm** (`bound_ok = 1` 100%) |

*Ghi chú toán học:* Trên trường hợp xấu nhất của bài báo là $y = 2^{254} \pmod{2^{255}-19}$, trace trong `pornin_proof_verify.csv` ghi nhận $\text{len}(a)+\text{len}(b)$ giảm **đúng 30 bit mỗi vòng** suốt 16 vòng ngoài đầu tiên (`510 -> 480 -> 450 -> ... -> 30`) và giảm nốt `29` bit ở vòng thứ 17 về trạng thái dừng `0 + 1 = 1` ($a = 0, b = 1$), khẳng định tính chặt (tightness) của cận Tim Taubert / Pornin Phụ lục A.

---

### 4b. Benchmark Nghịch đảo Modulo $\mathbb{F}_{2^{255}-19}$ trên Máy Hoàng (`pornin_bench_summary.csv`)

> **Cấu hình máy đo (Hoàng – dữ liệu chính thức trong `pornin_bench_summary.csv`):**
> - **CPU:** `12th Gen Intel(R) Core(TM) i9-12900H (14C/20T)` (TurboBoost & SMT đang bật)
> - **OS / Kiến trúc:** `Windows x86_64`
> - **Trình biên dịch & Cờ:** `gcc 16.1.0` | `-std=c11 -O3 -Wall -Wextra -D_POSIX_C_SOURCE=200809L`
> - **Bộ đếm & Giao thức:** `rdtsc+lfence` (ticks) & `QueryPerformanceCounter` (ns); đúng giao thức Pornin (2020) §3: chuỗi **100 phép nghịch đảo phụ thuộc nối tiếp** (`CHAIN = 100`), đo **2.000 lượt**, loại bỏ **1.000 lượt đầu** làm nóng, thống kê trên 1.000 lượt cuối; mã C11 thuần (không dùng inline assembly BMI2/ADX).

| Thuật toán | Mô tả cài đặt | Median Ticks | Min Ticks | Max Ticks | Median (ns) | Min (ns) | Max (ns) | Tỷ lệ vs `pornin_opt` |
| :--- | :--- | ---: | ---: | ---: | ---: | ---: | ---: | :---: |
| `flt` | $y^{p-2} \bmod p$ (254 sqr + 11 mul, 4×64-bit limbs) | 19,388.55 | 18,518.66 | 66,993.86 | 6,644.00 | 6,346.00 | 22,961.00 | **2.7363x** |
| `flt_5x51` | $y^{p-2} \bmod p$ (254 sqr + 11 mul, 5×51-bit lazy-carry) | 10,193.86 | 9,993.14 | 37,217.37 | 3,494.00 | 3,425.00 | 12,767.00 | **1.4387x** |
| `classic_ebgcd` | Algorithm 1 constant-time (cố định 509 bước 255-bit) | 25,972.63 | 22,771.04 | 93,613.66 | 8,901.00 | 7,803.00 | 32,091.00 | **3.6656x** |
| **`pornin_opt`** | **Algorithm 2 constant-time ($k=31$, $17 \times 30$ bước)** | **7,085.59** | **6,795.52** | **39,449.45** | **2,428.00** | **2,328.00** | **13,532.00** | **1.0000x** |

**Phân tích kết quả đối chiếu với bài báo gốc:**
1. **Tái lập chính xác tỷ lệ tăng tốc `FLT / Pornin`:** Trong bài báo Pornin (2020, Bảng 1, Intel Coffee Lake x86_64 viết bằng hợp ngữ BMI2/ADX), phép nghịch đảo FLT tối ưu tốn `9,175` chu kỳ so với `6,253` chu kỳ của Algorithm 2, đạt tỷ lệ **`1.4673x`** (`~1.467x`). Trên bản C11 thuần của nhóm, khi đặt cạnh bản FLT tối ưu biểu diễn 5×51-bit (`flt_5x51`, triệt tiêu chuỗi nhớ `carry` sau từng phép nhân tương tự kỹ thuật hợp ngữ Curve25519), tỷ lệ đo được là **`1.4387x`** — **chỉ lệch `-2.0%` so với bài báo gốc**. Nếu so với FLT biểu diễn 4×64-bit tiêu chuẩn (`flt`), `pornin_opt` nhanh hơn tới **`2.7363x`**.
2. **Hiệu quả nén vòng lặp trong `Classic / Pornin`:** Thay vì thực hiện 509 vòng lặp cộng/trừ/dịch trên toàn bộ 4 limb 256-bit (`classic_ebgcd`), việc gom 30 bước vào thanh ghi đơn 64-bit (`xa, xb, fg0, fg1`) giúp `pornin_opt` tăng tốc **`3.6656x`** mà vẫn giữ nguyên đặc tính hằng số thời gian (constant-time).
3. **Giải thích vật lý về `RDTSC invariant ticks` và TurboBoost:** Tỷ số `median_ticks / median_ns` ở cả 4 hàng đều hội tụ về hằng số $7085.59 / 2428.00 \approx \mathbf{2.918\text{ GHz}}$ (đúng bằng xung nhịp tham chiếu cơ sở ~2.9 GHz của bộ đếm Invariant TSC trên i9-12900H). Khi TurboBoost hoạt động, nhân P-core thực tế chạy ở ~4.8–5.0 GHz nên `1 RDTSC tick` tương ứng ~1.65–1.70 chu kỳ xung nhịp thực của nhân CPU (`RDTSC invariant ticks != true core cycles`). Do cả 4 thuật toán đều đo nối tiếp dưới cùng trạng thái xung nhịp ổn định (sau 1.000 lượt làm nóng), **tỷ lệ tương đối (`1.4387x`, `3.6656x`) hoàn toàn bất biến theo tần số** và phản ánh trung thực tương quan độ phức tạp vi kiến trúc.

---

### 4c. Đối chiếu Chéo Đa Phần cứng từ Lần chạy của Hiếu (Commit `5f8c87d`)

> **Cấu hình máy đo (Hiếu – trích xuất từ `git show 5f8c87d:Phase2_Week2/pornin_bench_summary.csv`):**
> - **CPU / OS / Trình biên dịch:** `13th Gen Intel(R) Core(TM) i5-13450HX (10C/16T)`, `Windows 11 Home 64-bit (26H2, build 26300)`, `gcc 16.2.0 (MSYS2 ucrt64)`; cắm sạc, ghim 1 lõi (`start /affinity 4`), không tắt TurboBoost *(tần số Invariant TSC suy ra từ dữ liệu: $4271.52 / 1636.00 \approx 2.611\text{ GHz}$)*
> - **Cờ biên dịch & Giao thức:** `-std=c11 -O3` | Giao thức Pornin (2020) §3 (`CHAIN = 100`, `MEASURES = 2000`, `DISCARD = 1000`).

| Thuật toán | Median Ticks | Min Ticks | Max Ticks | Median (ns) | Min (ns) | Max (ns) | Tỷ lệ vs `pornin_opt` | Đối chiếu bài báo (`1.467x`) |
| :--- | ---: | ---: | ---: | ---: | ---: | ---: | :---: | :---: |
| `flt` | 12,064.24 | 11,735.26 | 94,942.20 | 4,621.00 | 4,495.00 | 36,362.00 | **2.8243x** | — |
| `flt_5x51` | 6,584.69 | 6,210.70 | 49,435.50 | 2,523.00 | 2,379.00 | 18,939.00 | **1.5415x** | Lệch `+5.1%` |
| `classic_ebgcd` | 14,694.51 | 14,446.42 | 89,475.60 | 5,629.00 | 5,532.00 | 34,270.00 | **3.4401x** | — |
| **`pornin_opt`** | **4,271.52** | **4,213.20** | **49,371.38** | **1,636.00** | **1,614.00** | **18,916.00** | **1.0000x** | Chuẩn cơ sở |

*Nhận xét khả năng tái lập chéo:* Trên hai hệ thống phần cứng độc lập của hai thành viên, tỷ lệ `flt_5x51 / pornin_opt` lần lượt đạt **`1.4387x`** và **`1.5415x`**, kẹp sát hai phía quanh giá trị **`1.4673x`** của Pornin (2020); tương tự tỷ lệ `classic_ebgcd / pornin_opt` ổn định trong khoảng **`3.44x – 3.67x`**, chứng minh kết luận thực nghiệm vững chắc và không phụ thuộc cục bộ vào một máy đơn lẻ.

---

### 4d. Khảo sát 4 Biến thể GCD 32/64-bit theo Mức Tối ưu hóa `-O0`, `-O2`, `-O3` (`gcd_ctz_bench`)

> **Cấu hình máy đo (`gcd_ctz_bench_O0.csv`, `gcd_ctz_bench_O2.csv`, `gcd_ctz_bench_O3.csv`):**
> - **CPU / OS / Trình biên dịch:** `13th Gen Intel(R) Core(TM) i5-13450HX (10C/16T)`, `Windows 11 Home 64-bit (26H2, build 26300)`, `gcc 16.2.0 (MSYS2 ucrt64)`; cắm sạc, ghim 1 lõi (`start /affinity 4`), không tắt TurboBoost
> - **Cờ biên dịch:** `-std=c11` kết hợp lần lượt `-O0`, `-O2`, `-O3`
> - **Giao thức & Dữ liệu:** Đồng bộ 100% tập dữ liệu Tuần 1 (`NPAIRS = 1000`, `SEED = 20261218`, `200.000` lời gọi/lượt đo, đo xen kẽ 4 hàm qua `RUNS = 9` lượt lấy `median_ns`).

| Độ rộng | Tập dữ liệu | Thuật toán | `-O0` Median (ns) | `-O0` vs Euclid | `-O2` Median (ns) | `-O2` vs Euclid | `-O3` Median (ns) | `-O3` vs Euclid |
| :---: | :--- | :--- | ---: | :---: | ---: | :---: | ---: | :---: |
| **32-bit** | `random` | `euclid` | 83.852 | 1.000x | 44.651 | 1.000x | 39.286 | 1.000x |
| | | `naive` | 286.315 | 0.293x | 180.442 | 0.247x | 161.531 | 0.243x |
| | | `ctz` | 143.382 | 0.585x | 60.016 | 0.744x | 61.582 | 0.638x |
| | | **`branchless`** | **62.840** | **1.334x** | **33.757** | **1.323x** | **34.285** | **1.146x** |
| **32-bit** | `coprime` | `euclid` | 84.383 | 1.000x | 44.249 | 1.000x | 40.185 | 1.000x |
| | | `naive` | 294.469 | 0.287x | 163.806 | 0.270x | 165.442 | 0.243x |
| | | `ctz` | 154.387 | 0.547x | 61.011 | 0.725x | 63.078 | 0.637x |
| | | **`branchless`** | **63.798** | **1.323x** | **32.211** | **1.374x** | **35.267** | **1.139x** |
| **32-bit** | `structured` | `euclid` | 3.212 | 1.000x | 1.752 | 1.000x | 1.742 | 1.000x |
| | | `naive` | 5.926 | 0.542x | 2.942 | 0.596x | 2.934 | 0.594x |
| | | `ctz` | 5.378 | 0.597x | 1.434 | 1.222x | 1.440 | 1.210x |
| | | **`branchless`** | 4.562 | 0.704x | **1.315** | **1.332x** | **1.315** | **1.326x** |
| **32-bit** | `fibonacci` | `euclid` | 202.629 | 1.000x | 117.678 | 1.000x | 117.323 | 1.000x |
| | | `naive` | 102.769 | 1.972x | 36.355 | 3.237x | 36.408 | 3.222x |
| | | **`ctz`** | 65.376 | 3.099x | **16.242** | **7.245x** | **16.425** | **7.143x** |
| | | `branchless` | **64.549** | **3.139x** | 33.127 | 3.552x | 34.123 | 3.438x |
| **64-bit** | `random` | `euclid` | 234.230 | 1.000x | 140.939 | 1.000x | 138.660 | 1.000x |
| | | `naive` | 542.838 | 0.431x | 324.175 | 0.435x | 325.074 | 0.427x |
| | | `ctz` | 297.868 | 0.786x | 143.700 | 0.981x | 140.177 | 0.989x |
| | | **`branchless`** | **126.691** | **1.849x** | **68.103** | **2.069x** | **68.614** | **2.021x** |
| **64-bit** | `coprime` | `euclid` | 242.500 | 1.000x | 142.661 | 1.000x | 142.894 | 1.000x |
| | | `naive` | 557.581 | 0.435x | 330.403 | 0.432x | 332.396 | 0.430x |
| | | `ctz` | 293.601 | 0.826x | 144.311 | 0.989x | 142.096 | 1.006x |
| | | **`branchless`** | **128.491** | **1.887x** | **69.004** | **2.067x** | **68.878** | **2.075x** |
| **64-bit** | `structured` | `euclid` | 3.450 | 1.000x | 2.949 | 1.000x | 2.954 | 1.000x |
| | | `naive` | 5.683 | 0.607x | 2.872 | 1.027x | 2.979 | 0.991x |
| | | `ctz` | 5.100 | 0.676x | 1.458 | 2.022x | 1.464 | 2.018x |
| | | **`branchless`** | 4.640 | 0.743x | **1.315** | **2.243x** | **1.344** | **2.198x** |
| **64-bit** | `fibonacci` | `euclid` | 506.815 | 1.000x | 357.299 | 1.000x | 356.664 | 1.000x |
| | | `naive` | 197.903 | 2.561x | 69.272 | 5.158x | 70.988 | 5.024x |
| | | **`ctz`** | 157.043 | 3.227x | **35.277** | **10.128x** | **36.523** | **9.766x** |
| | | `branchless` | **120.238** | **4.215x** | 65.550 | 5.451x | 64.696 | 5.513x |

**Nhận xét điểm nút kiến trúc:**
- **Từ `naive` sang `ctz`:** Thay vòng lặp `while ((b & 1) == 0) b >>= 1` bằng lệnh phần cứng `TZCNT`/`BSF` (`__builtin_ctzll`) giúp rút thời gian 64-bit `random` ở `-O3` từ `325.1 ns` xuống `140.2 ns` (ngang bằng `euclid` `138.7 ns`), nhưng vẫn bị nghẽn bởi nhánh `if (a > b)` khó dự đoán (~50% xác suất).
- **Từ `ctz` sang `branchless`:** Xóa bỏ hoàn toàn nhánh `if (a > b)` bằng mặt nạ bit giúp triệt tiêu chi phí branch misprediction (~15–20 chu kỳ/lần đoán sai), đưa thời gian 64-bit `random`/`coprime` xuống **`68.6 – 68.9 ns` (nhanh gấp đôi Euclid: `2.02x – 2.08x`)** — giải thích trọn vẹn vì sao Binary GCD tối ưu vượt xa Euclid trên CPU hiện đại. Ngược lại trên tập `fibonacci` (có cấu trúc lặp tiền định nên bộ dự đoán nhánh của CPU đoán trúng gần 100%), bản `ctz` đạt đỉnh **`9.77x – 10.13x`** so với Euclid 64-bit.

---

### 4e. Trực quan hóa Định lý Lamé (`plot_lame.py`)

![Biểu đồ kiểm chứng Định lý Lamé](lame_steps_vs_bits.png)

- Các điểm Fibonacci $(F_{n+1}, F_n)$ (đọc từ `../Phase2_Week1/lame_verify.csv`) nằm sát ngay dưới đường cận Lamé $k \log_\varphi(2) + 1 \approx 1.44k + 1$ ở mọi độ dài bit (ví dụ $b = F_{92}$ có 63 bit cần 91 bước, cận là $\approx 91.75$), xác nhận Fibonacci liên tiếp là trường hợp xấu nhất và cận Lamé là chặt.
- Ngược lại, số bước của cặp ngẫu nhiên (trung bình và lớn nhất trên 2.000 cặp/độ dài bit) tăng tuyến tính với độ dốc thấp hơn hẳn (trung bình chỉ $\approx 37$ bước ở 64 bit), cho thấy trường hợp xấu nhất hiếm khi xảy ra trên dữ liệu thực tế.

---

## 5. Tài liệu Tham khảo

1. **Thomas Pornin (2020)**, *"Optimized Binary GCD for Modular Inversion"*, IACR Cryptology ePrint Archive, Report 2020/972 (bản cập nhật có ghi nhận hiệu đính giới hạn $k - 1$ bước trong của **Tim Taubert**). URL: https://eprint.iacr.org/2020/972
2. **Gabriel Lamé (1844)**, *"Note sur la limite du nombre des divisions dans la recherche du plus grand commun diviseur entre deux nombres entiers"*, Comptes Rendus de l'Académie des Sciences, 19, 867–870.
3. **Josef Stein (1967)**, *"Computational problems associated with Racah algebra"*, Journal of Computational Physics, 1(3), 397–405.
4. **Daniel Lemire (2013)**, *"Fastest way to compute the greatest common divisor"* (cài đặt Binary GCD với `__builtin_ctz` và biến thể branchless của Ralph Corderoy). URL: https://lemire.me/blog/2013/12/26/fastest-way-to-compute-the-greatest-common-divisor/
5. **Daniel J. Bernstein (2006)**, *"Curve25519: new Diffie-Hellman speed records"*, Public Key Cryptography – PKC 2006, LNCS 3958, pp. 207–228 (chuỗi cộng tối ưu 254 bình phương + 11 nhân cho $\mathbb{F}_{2^{255}-19}$ và biểu diễn radix-$2^{51}$).

---

## 6. Bảng Khai báo Sử dụng AI Chi tiết theo Từng File (`Phase2_Week2/`)

| Tên file | Thành viên phụ trách | Công cụ AI sử dụng | Phần công việc AI hỗ trợ | Phần sinh viên tự kiểm chứng, hiệu chỉnh & chịu trách nhiệm |
| :--- | :---: | :--- | :--- | :--- |
| `timer_portable.h` | Nguyễn Đức Hoàng | Gemini / Google Antigravity | Gợi ý khung `#ifdef` đa nền tảng C11 cho `__rdtsc()` + `_mm_lfence()`, `QueryPerformanceCounter`, `clock_gettime` và `atomic_signal_fence`. | Kiểm tra tính tương thích chuẩn `-std=c11 -Wall -Wextra` (không dùng inline assembly), kiểm tra thứ tự macro `_POSIX_C_SOURCE=200809L` cho Ubuntu GCC 13.3.0. |
| `Makefile` | Nguyễn Đức Hoàng & Hoàng Minh Hiếu | Gemini / Google Antigravity (Hoàng); Claude Code (Hiếu) | Antigravity: khởi tạo cấu trúc target đa nền tảng (`OS == Windows_NT` vs `uname -s`), truyền `-DBUILD_FLAGS`. Claude: hướng dẫn cách build 3 mức tối ưu `-O0/-O2/-O3`, viết nháp phần `bench-ctz`. | Hiếu: viết một Makefile đơn giản, so hai bản, chọn bản mẫu của Claude, duyệt trước khi push. Hoàng: hợp nhất xung đột merge (`a4646c4`), kiểm chứng `make clean` không xóa `.csv` và build 0 cảnh báo. |
| `pornin_25519.h`<br>`pornin_25519.c` | Nguyễn Đức Hoàng | Gemini / Google Antigravity | Hỗ trợ cài đặt khung số học 4-limb `u256_t`, chuỗi mũ FLT, Algorithm 1 (509 bước) và Algorithm 2 Pornin ($k=31$, nén hệ số vào `uint64_t`, `pornin_modinv_u64` với $k=20$). | Tự kiểm tra toán học hằng số $2^{-510} \equiv 361^{-1} \pmod{2^{255}-19}$, phát hiện và **sửa lỗi tràn bit nhớ 64-bit khi cộng tích chéo trong `fe25519_sqr`**, kiểm chứng độ lệch giải nén $(2^{31}-1)$ và bản sửa lỗi Tim Taubert ($k-1=30$). |
| `pornin_test.c`<br>`pornin_proof_verify.csv` | Nguyễn Đức Hoàng | Gemini / Google Antigravity | Sinh khung kiểm thử vector cố định, 10.000 mẫu ngẫu nhiên `xorshift64*` và hàm xuất bảng trace Phụ lục A. | Thiết kế bộ test hợp số lẻ 64-bit ($15$, $(10^9+7)(10^9+9)$, $2^{64}-1$) gồm cả phần tử không khả nghịch; ép chế độ ghi nhị phân `"wb"` (LF) để CSV tất định (SHA-256 cố định trên Windows; thiết kế để tái sinh trùng byte-for-byte trên Ubuntu). |
| `pornin_bench.c`<br>`pornin_bench_summary.csv` | Hoàng Minh Hiếu & Nguyễn Đức Hoàng | Claude Code (Hiếu); Gemini / Google Antigravity (Hoàng) | Claude: hướng dẫn cách đo theo bài báo; viết bản nháp làm mẫu (`55159c9`), gồm hàm `flt_5x51`; hỗ trợ tìm nguyên nhân tỷ lệ FLT/Pornin lệch và chạy đo trên máy Hiếu (`5f8c87d`). Antigravity: hỗ trợ Hoàng bổ sung header metadata & cột cấu hình CSV. | Hiếu: chọn bài báo Pornin (2020), quyết định thêm `flt_5x51`; viết một bản GCD với số vòng cố định, so hai bản, chọn bản mẫu của Claude; duyệt kết quả. Hoàng: phát hiện và bổ sung `fe25519_reduce()` đầu vào cho `flt_5x51`, chạy đo thực tế trên i9-12900H và phân tích sai khác Invariant TSC vs core cycles. |
| `gcd_ctz_bench.c`<br>`gcd_ctz_bench_O0.csv`<br>`gcd_ctz_bench_O2.csv`<br>`gcd_ctz_bench_O3.csv` | Hoàng Minh Hiếu | Claude Code; Gemini (kế hoạch tuần 2) | Hướng dẫn cách dùng `ctz` (theo Lemire/Corderoy) và bỏ rẽ nhánh; viết bản nháp làm mẫu; hỗ trợ kiểm tra (200.289 cặp cho bản mẫu, 100.000 cặp cho bản của Hiếu) và chạy đo ở `-O0/-O2/-O3`. | Học theo bản mẫu, viết lại một bản Binary GCD dùng `ctz`, đúng trên 100.000 cặp. So hai bản, chọn bản mẫu vì tối ưu hơn. Chuẩn bị máy đo, duyệt kết quả. |
| `plot_lame.py`<br>`lame_steps_vs_bits.png` | Hoàng Minh Hiếu & Nguyễn Đức Hoàng | Claude Code (Hiếu); Gemini / Google Antigravity (Hoàng) | Claude: hướng dẫn cách so số bước với cận Lamé; viết bản nháp làm mẫu và vẽ đồ thị. Antigravity: bổ sung `matplotlib.use("Agg")`. | Hiếu: viết một chương trình C vẽ biểu đồ ra SVG, so hai bản, chọn bản mẫu của Claude; duyệt kết quả. Hoàng: kiểm tra khớp cột CSV Tuần 1 và thêm backend `Agg` cho môi trường Linux headless. |
| `README_week2.md` | Nguyễn Đức Hoàng & Hoàng Minh Hiếu | Gemini / Google Antigravity (Hoàng); Claude Code (Hiếu) | Antigravity hỗ trợ Hoàng dựng khung 6 mục, trích bảng commit từ `git log --stat`, tổng hợp số liệu từ các file CSV và soạn phần phân tích; Claude hỗ trợ Hiếu lấy và điền cấu hình máy ở Bảng 4c, 4d, soạn các dòng khai báo AI của Hiếu, đối chiếu lại số liệu các bảng 4b, 4c, 4d với CSV. | Hoàng đối chiếu từng con số với CSV gốc, kiểm tra SHA-256 thực tế của `pornin_proof_verify.csv` và chỉnh các khẳng định về Linux cho trung thực; Hiếu xác nhận cấu hình máy và các dòng khai báo AI của mình. |

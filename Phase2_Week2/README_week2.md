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
| `c040617`<br>`ed699f7`<br>`27a2dd6` | **Hoàng Minh Hiếu**<br>(`25110020@student.hcmute.edu.vn`) | `gcd_ctz_bench.c`<br>`gcd_ctz_bench_O0.csv`<br>`gcd_ctz_bench_O2.csv`<br>`gcd_ctz_bench_O3.csv`<br>`gcd_repeat_pairs.csv` | Thêm hàm `gcd_stein_ctz` của Hiếu vào benchmark, đo lại 3 mức tối ưu và thêm phép thử cặp lặp lại. |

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

# 4. Chạy benchmark 5 biến thể GCD (Euclid / Naive / CTZ / Branchless / Stein-CTZ) ở cả -O0, -O2, -O3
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

### 4d. Khảo sát 5 Biến thể GCD 32/64-bit theo Mức Tối ưu hóa `-O0`, `-O2`, `-O3` (`gcd_ctz_bench`)

> **Cấu hình máy đo (`gcd_ctz_bench_O0.csv`, `gcd_ctz_bench_O2.csv`, `gcd_ctz_bench_O3.csv`):**
> - **CPU / OS / Trình biên dịch:** `13th Gen Intel(R) Core(TM) i5-13450HX (10C/16T)`, `Windows 11 Home 64-bit (26H2, build 26300)`, `gcc 16.2.0 (MSYS2 ucrt64)`; cắm sạc, ghim 1 lõi (`start /affinity 4`), không tắt TurboBoost
> - **Cờ biên dịch:** `-std=c11` kết hợp lần lượt `-O0`, `-O2`, `-O3`
> - **Giao thức & Dữ liệu:** Đồng bộ 100% tập dữ liệu Tuần 1 (`NPAIRS = 1000`, `SEED = 20261218`, `200.000` lời gọi/lượt đo, đo xen kẽ 5 hàm qua `RUNS = 9` lượt lấy `median_ns`). `stein_ctz` là bản Binary GCD dùng `ctz` do Hiếu viết (`gcd_stein_ctz`, 64-bit; phần 32-bit gọi chung hàm này).

| Độ rộng | Tập dữ liệu | Thuật toán | `-O0` Median (ns) | `-O0` vs Euclid | `-O2` Median (ns) | `-O2` vs Euclid | `-O3` Median (ns) | `-O3` vs Euclid |
| :---: | :--- | :--- | ---: | :---: | ---: | :---: | ---: | :---: |
| **32-bit** | `random` | `euclid` | 77.665 | 1.000x | 54.971 | 1.000x | 45.681 | 1.000x |
| | | `naive` | 321.437 | 0.242x | 180.439 | 0.305x | 182.060 | 0.251x |
| | | `ctz` | 169.289 | 0.459x | 62.199 | 0.884x | 65.212 | 0.700x |
| | | `branchless` | **69.892** | **1.111x** | **36.342** | **1.513x** | **38.913** | **1.174x** |
| | | `stein_ctz` | 148.204 | 0.524x | 65.823 | 0.835x | 63.910 | 0.715x |
| **32-bit** | `coprime` | `euclid` | 80.023 | 1.000x | 59.133 | 1.000x | 45.745 | 1.000x |
| | | `naive` | 333.950 | 0.240x | 185.114 | 0.319x | 180.407 | 0.254x |
| | | `ctz` | 161.375 | 0.496x | 69.113 | 0.856x | 65.658 | 0.697x |
| | | `branchless` | **74.243** | **1.078x** | **37.385** | **1.582x** | **39.583** | **1.156x** |
| | | `stein_ctz` | 147.083 | 0.544x | 65.244 | 0.906x | 65.157 | 0.702x |
| **32-bit** | `structured` | `euclid` | **3.222** | **1.000x** | 2.035 | 1.000x | 2.106 | 1.000x |
| | | `naive` | 6.541 | 0.493x | 3.440 | 0.592x | 3.337 | 0.631x |
| | | `ctz` | 6.136 | 0.525x | 1.678 | 1.213x | 1.679 | 1.255x |
| | | `branchless` | 4.966 | 0.649x | **1.550** | **1.313x** | **1.552** | **1.357x** |
| | | `stein_ctz` | 8.684 | 0.371x | 2.192 | 0.928x | 2.192 | 0.961x |
| **32-bit** | `fibonacci` | `euclid` | 223.255 | 1.000x | 138.380 | 1.000x | 131.436 | 1.000x |
| | | `naive` | 113.059 | 1.975x | 40.521 | 3.415x | 40.325 | 3.259x |
| | | `ctz` | 74.823 | 2.984x | 17.676 | 7.829x | 18.099 | 7.262x |
| | | `branchless` | 70.902 | 3.149x | 37.058 | 3.734x | 38.404 | 3.422x |
| | | `stein_ctz` | **69.665** | **3.205x** | **16.457** | **8.409x** | **16.581** | **7.927x** |
| **64-bit** | `random` | `euclid` | 248.956 | 1.000x | 149.719 | 1.000x | 148.001 | 1.000x |
| | | `naive` | 618.646 | 0.402x | 378.264 | 0.396x | 363.058 | 0.408x |
| | | `ctz` | 328.928 | 0.757x | 157.982 | 0.948x | 155.361 | 0.953x |
| | | `branchless` | **144.924** | **1.718x** | **77.171** | **1.940x** | **75.606** | **1.958x** |
| | | `stein_ctz` | 282.578 | 0.881x | 161.047 | 0.930x | 157.817 | 0.938x |
| **64-bit** | `coprime` | `euclid` | 248.881 | 1.000x | 155.948 | 1.000x | 151.297 | 1.000x |
| | | `naive` | 627.078 | 0.397x | 368.288 | 0.423x | 371.728 | 0.407x |
| | | `ctz` | 333.749 | 0.746x | 159.925 | 0.975x | 163.918 | 0.923x |
| | | `branchless` | **145.328** | **1.713x** | **78.057** | **1.998x** | **77.611** | **1.949x** |
| | | `stein_ctz` | 293.444 | 0.848x | 161.556 | 0.965x | 162.070 | 0.934x |
| **64-bit** | `structured` | `euclid` | **3.784** | **1.000x** | 3.050 | 1.000x | 3.362 | 1.000x |
| | | `naive` | 6.454 | 0.586x | 3.931 | 0.776x | 3.068 | 1.096x |
| | | `ctz` | 5.378 | 0.703x | **1.472** | **2.072x** | 1.546 | 2.174x |
| | | `branchless` | 4.870 | 0.777x | 1.631 | 1.871x | **1.423** | **2.363x** |
| | | `stein_ctz` | 9.099 | 0.416x | 1.944 | 1.570x | 2.192 | 1.534x |
| **64-bit** | `fibonacci` | `euclid` | 568.451 | 1.000x | 429.776 | 1.000x | 400.418 | 1.000x |
| | | `naive` | 228.130 | 2.492x | 82.504 | 5.209x | 77.388 | 5.174x |
| | | `ctz` | 178.561 | 3.184x | **41.563** | **10.340x** | **40.484** | **9.891x** |
| | | `branchless` | 138.243 | 4.112x | 72.871 | 5.898x | 73.430 | 5.453x |
| | | `stein_ctz` | **113.133** | **5.025x** | 46.263 | 9.290x | 41.861 | 9.565x |

**Nhận xét điểm nút kiến trúc:**
- **Từ `naive` sang `ctz`:** Thay vòng lặp `while ((b & 1) == 0) b >>= 1` bằng lệnh phần cứng `TZCNT`/`BSF` (`__builtin_ctzll`) giúp rút thời gian 64-bit `random` ở `-O3` từ `363.1 ns` xuống `155.4 ns` (gần bằng `euclid` `148.0 ns`), nhưng vẫn còn nhánh `if (a > b)` khó dự đoán.
- **Bản của Hiếu (`stein_ctz`):** ngang với bản mẫu `ctz` (64-bit `random` ở `-O3`: `157.8 ns` so với `155.4 ns`), vì hai bản dùng cùng thuật toán. Ở `-O0` bản này nhanh hơn (`282.6 ns` so với `328.9 ns`).
- **Từ `ctz` sang `branchless`:** Xóa nhánh `if (a > b)` bằng mặt nạ bit đưa thời gian 64-bit `random`/`coprime` ở `-O3` xuống **`75.6 – 77.6 ns`** (nhanh hơn Euclid `1.95x – 1.96x`). Lý do hợp lý nhất là không còn đoán sai nhánh; nhóm chưa đo trực tiếp số lần đoán sai. Trên tập `fibonacci`, bản `ctz` đạt **`9.89x – 10.34x`** so với Euclid 64-bit (`-O3`, `-O2`).
- **Ảnh hưởng của cặp lặp lại (`gcd_repeat_pairs.csv`, `./gcd_ctz_bench_O3 --repeat`):** tập `fibonacci` chỉ có tối đa 10 cặp khác nhau lặp lại nhiều lần. Thử với số `random` 64-bit, vẫn 1.000 lời gọi mỗi lượt nhưng ít cặp khác nhau hơn:

  | Số cặp khác nhau | `euclid` | `naive` | `ctz` | `branchless` | `stein_ctz` |
  | ---: | ---: | ---: | ---: | ---: | ---: |
  | 1000 | 154.4 | 368.5 | 158.3 | 78.5 | 165.2 |
  | 100 | 108.6 | 234.4 | 40.2 | 68.7 | 41.1 |
  | 10 | 103.1 | 74.3 | 40.0 | 67.4 | 41.0 |

  Khi chỉ còn 10 cặp, `naive` giảm từ `368.5` xuống `74.3 ns` và `ctz` từ `158.3` xuống `40.0 ns`, còn `branchless` chỉ từ `78.5` xuống `67.4 ns`. Vì vậy các bản có rẽ nhánh trông nhanh hơn thực tế trên tập `fibonacci`; `branchless` ít bị ảnh hưởng mà vẫn nhanh hơn Euclid `5.45x` (64-bit, `-O3`).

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
| `gcd_ctz_bench.c`<br>`gcd_ctz_bench_O0.csv`<br>`gcd_ctz_bench_O2.csv`<br>`gcd_ctz_bench_O3.csv`<br>`gcd_repeat_pairs.csv` | Hoàng Minh Hiếu | Claude Code; Gemini (kế hoạch tuần 2) | Hướng dẫn cách dùng `ctz` (theo Lemire/Corderoy) và bỏ rẽ nhánh; viết bản mẫu gồm `ctz`, `branchless`, chương trình đo và phép thử `--repeat`; ghép hàm của Hiếu vào chương trình đo; hỗ trợ kiểm tra 200.289 cặp và chạy đo ở `-O0/-O2/-O3`. | Học theo bản mẫu, viết hàm `gcd_stein_ctz` (`c040617`): đúng trên 200.289 cặp, tốc độ ngang bản mẫu `ctz` trên số random. Bản mẫu `branchless` nhanh hơn nên chọn làm bản tối ưu. Chuẩn bị máy đo, duyệt kết quả. |
| `plot_lame.py`<br>`lame_steps_vs_bits.png` | Hoàng Minh Hiếu & Nguyễn Đức Hoàng | Claude Code (Hiếu); Gemini / Google Antigravity (Hoàng) | Claude: hướng dẫn cách so số bước với cận Lamé; viết bản nháp làm mẫu và vẽ đồ thị. Antigravity: bổ sung `matplotlib.use("Agg")`. | Hiếu: viết một chương trình C vẽ biểu đồ ra SVG, so hai bản, chọn bản mẫu của Claude; duyệt kết quả. Hoàng: kiểm tra khớp cột CSV Tuần 1 và thêm backend `Agg` cho môi trường Linux headless. |
| `README_week2.md` | Nguyễn Đức Hoàng & Hoàng Minh Hiếu | Gemini / Google Antigravity (Hoàng); Claude Code (Hiếu) | Antigravity hỗ trợ Hoàng dựng khung 6 mục, trích bảng commit từ `git log --stat`, tổng hợp số liệu từ các file CSV và soạn phần phân tích; Claude hỗ trợ Hiếu lấy và điền cấu hình máy ở Bảng 4c, 4d, soạn các dòng khai báo AI của Hiếu, đối chiếu lại số liệu các bảng 4b, 4c, 4d với CSV. | Hoàng đối chiếu từng con số với CSV gốc, kiểm tra SHA-256 thực tế của `pornin_proof_verify.csv` và chỉnh các khẳng định về Linux cho trung thực; Hiếu xác nhận cấu hình máy và các dòng khai báo AI của mình. |

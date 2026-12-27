# Phase 2 – Tuần 3: Batch GCD Săn Khóa RSA Yếu (Heninger et al. 2012) & Tái lập Đa Nền tảng Ubuntu WSL2

**Nhóm thực hiện:**
- **Hoàng Minh Hiếu** – MSSV: `25110020` (`25110020@student.hcmute.edu.vn`)
- **Nguyễn Đức Hoàng** – MSSV: `25110022` (`25110022@student.hcmute.edu.vn`)

---

## 1. Tổng quan Yêu cầu 5 (Batch GCD săn khóa RSA yếu)

Thư mục `Phase2_Week3/` hoàn thiện **Yêu cầu 5** của đồ án (ứng dụng GCD trên dữ liệu quy mô lớn và phân tích độ mở rộng thuật toán), mô phỏng cuộc tấn công săn khóa RSA dùng chung thừa số nguyên tố theo **Heninger et al. (2012)** (*"Mining Your Ps and Qs"*) và thuật toán **Batch GCD** của **Bernstein (2004)**:

- **Bản chất bài toán:** Khi hai khóa công khai RSA $N_i = p \cdot q_i$ và $N_j = p \cdot q_j$ vô tình dùng chung một số nguyên tố $p$ (do bộ sinh số ngẫu nhiên thiếu entropy trên thiết bị nhúng/máy chủ), phép tính $\gcd(N_i, N_j) = p$ lập tức phân tích được cả hai khóa mà không cần giải bài toán phân tích thừa số nguyên tố. Từ thừa số $p$ bị lộ, kẻ tấn công dùng **Extended GCD (Tuần 1)** tính $\varphi(N_i) = (p-1)(q_i-1)$ và khôi phục khóa bí mật $d = e^{-1} \bmod \varphi(N_i)$.
- **Vượt rào cản $O(N^2)$ bằng Batch GCD thuần C11 (không phụ thuộc GMP):**
  - Cách đối chiếu từng cặp (**Pairwise GCD**) cần $\binom{N}{2} = \frac{N(N-1)}{2}$ phép gọi GCD — dù đã dùng **Euclid (Tuần 1)** hay tối ưu **Branchless/CTZ Binary GCD (Tuần 2)**, độ phức tạp vẫn là $O(N^2)$.
  - **Batch GCD** xây dựng thư viện số nguyên lớn thuần C11 (`bigint.c`, base $2^{64}$, nhân/bình phương **Karatsuba** $O(n^{1.585})$, chia **Knuth D** kết hợp **Newton-Raphson / Barrett** $O(M(n))$), tính **Product Tree** ($P = \prod N_i$), đổ xuống **Remainder Tree** ($R_i = P \bmod N_i^2$), rồi trích thừa số tại lá bằng $g_i = \gcd(N_i, R_i / N_i)$ với Branchless/CTZ Binary GCD — giảm độ phức tạp xuống gần tuyến tính $O(M(N)\log N)$.
- **Liên kết báo cáo tổng hợp cuối kỳ:** Xem dàn ý chi tiết cấu trúc 6 chương + phụ lục và phân công viết tại [REPORT_OUTLINE.md](REPORT_OUTLINE.md).

---

## 2. Cấu trúc Thư mục & Phân công 60/40 (0 Xung đột File)

Toàn bộ `Phase2_Week3/` được tổ chức tách biệt rạch ròi giữa hai thành viên (**10 file của Hoàng — 60%**, **8 file chính + thư mục `ubuntu_wsl2/` gồm 7 file CSV tái lập Ubuntu của Hiếu — 40%**), không xung đột quyền sở hữu file:

| Thành viên | Tệp / Thư mục trong `Phase2_Week3/` | Vai trò chính |
| :--- | :--- | :--- |
| **Nguyễn Đức Hoàng**<br>(`25110022`, 60%) | `bigint.h`, `bigint.c` | Thư viện số nguyên lớn không dấu thuần C11 (base $2^{64}$, không GMP): schoolbook + Karatsuba (`bi_mul`, `bi_sqr`), 1-limb + Knuth Algorithm D + chia nhanh Newton-Raphson/Barrett (`bi_divmod`, `bi_mod`), kèm bộ tự kiểm tra `bi_run_selftest()`. |
| | `batch_gcd.h`, `batch_gcd.c` | Cài đặt thuật toán Batch GCD (Product Tree, Remainder Tree giải phóng tầng sớm để tối ưu RAM, bước lá Binary GCD dùng `__builtin_ctzll`) và phiên bản thống kê 3 pha `batch_gcd_scan_stats()`. |
| | `batch_gcd_test.c` | Bộ kiểm thử toàn diện: gọi `bi_run_selftest()`, kiểm tra 9 ca biên thủ công (`n = 0, 1, 2, 3, 5, 7`, cụm 4 khóa, khóa trùng, khóa lộ cả `p` và `q`), đối chiếu chéo 100% với Pairwise trên `N = 64..2048` và khôi phục/giải mã RSA. |
| | `batch_gcd_verify.csv` | Bảng đối chiếu tất định 100% (mở `"wb"`, thuần LF `\n`, không chứa thời gian chạy) giữa Euclid, Branchless và Batch GCD. |
| | `batch_gcd_bench.c` | Benchmark quy mô lớn `N = 256..32768` so sánh Pairwise Euclid, Pairwise Branchless và Batch GCD (tách thời gian 3 pha), tái sử dụng trực tiếp `../Phase2_Week2/timer_portable.h` và nhận diện CPU qua `CPUID`. |
| | `batch_gcd_bench.csv` | Dữ liệu đo benchmark chính thức trên Windows (`i9-12900H`, `gcc 16.1.0`), kèm 6 dòng metadata `#`. |
| | `Makefile` | Tự động hóa build/test/bench khả chuyển Windows (MinGW) & Ubuntu Linux (`all`, `test`, `bench`, `clean` bảo toàn CSV/PNG). |
| | `README_week3.md` | Tài liệu tổng hợp kỹ thuật, phân tích thực nghiệm, đối chiếu Windows vs. Ubuntu WSL2 và khai báo AI Tuần 3. |
| **Hoàng Minh Hiếu**<br>(`25110020`, 40%) | `rsa_dataset.h`, `rsa_dataset.c` | Bộ sinh tập khóa RSA 64-bit tất định (`xorshift64*`, Miller-Rabin cơ số `{2, 7, 61}` chính xác tuyệt đối cho 32-bit), cài sẵn cụm 2–5 khóa chung thừa số và 1 cặp khóa trùng hoàn toàn khi `weak >= 4`. |
| | `pairwise_gcd.h`, `pairwise_gcd.c` | Hai bộ quét Pairwise $O(N^2)$ (`pairwise_gcd_euclid`, `pairwise_gcd_branchless`) làm mốc đối chiếu và hàm `rsa_recover_and_verify()` khôi phục $d$ bằng Extended Euclid rồi kiểm tra $(m^e)^d \equiv m \pmod N$. |
| | `rsa_pairwise_test.c` | Bộ kiểm thử 727 phép kiểm tra cho nguyên tố `< 10^6` (đối chiếu sàng Eratosthenes), sinh khóa, Pairwise GCD và khôi phục $d$. |
| | `plot_batch_gcd.py`, `batch_gcd_scaling.png` | Script Python (`matplotlib`, backend `Agg`) đọc `batch_gcd_bench.csv`, hồi quy độ dốc log-log và xuất biểu đồ 2 khung so sánh thời gian & tỷ lệ tăng tốc. |
| | `REPORT_OUTLINE.md` | Dàn ý báo cáo cuối kỳ 6 chương + phụ lục, ánh xạ 5 yêu cầu đề bài và phân công viết/đọc duyệt giữa hai thành viên. |
| | `ubuntu_wsl2/` *(7 file CSV)* | Bộ số liệu chạy tái lập toàn bộ cả 3 tuần trên **Ubuntu 24.04 WSL2 (GCC 13.3.0)**: `week1_bench.csv`, `gcd_ctz_bench_O0.csv`, `gcd_ctz_bench_O2.csv`, `gcd_ctz_bench_O3.csv`, `gcd_repeat_pairs.csv`, `pornin_bench_summary.csv`, `batch_gcd_bench.csv`. |

---

## 3. Hướng dẫn Biên dịch & Tái lập Đa nền tảng (Windows & Ubuntu Linux)

Mọi tệp nguồn C trong `Phase2_Week3/` đều tuân thủ chuẩn **C11 + POSIX** với cờ `-std=c11 -O3 -Wall -Wextra -D_POSIX_C_SOURCE=200809L` và đã được **kiểm chứng biên dịch thực tế đạt 0 lỗi, 0 cảnh báo** trên cả hai môi trường:
- **Windows x86_64 (Hoàng):** `12th Gen Intel(R) Core(TM) i9-12900H`, MinGW-w64 / w64devkit `gcc 16.1.0`.
- **Ubuntu 24.04 WSL2 Linux x86_64 (Hiếu):** `13th Gen Intel(R) Core(TM) i5-13450HX`, `gcc 13.3.0` (xác nhận trực tiếp qua metadata trong `ubuntu_wsl2/batch_gcd_bench.csv` và `ubuntu_wsl2/pornin_bench_summary.csv`).

```bash
# 1. Biên dịch toàn bộ 4 chương trình (bigint_selftest, rsa_pairwise_test, batch_gcd_test, batch_gcd_bench)
make -C Phase2_Week3 all

# 2. Chạy toàn bộ 3 bộ kiểm thử tự động & tái sinh file tất định Phase2_Week3/batch_gcd_verify.csv
make -C Phase2_Week3 test

# 3. Chạy benchmark quy mô lớn N = 256..32768 -> Phase2_Week3/batch_gcd_bench.csv
make -C Phase2_Week3 bench

# 4. Tái tạo biểu đồ mở rộng quy mô (chạy từ gốc repo hoặc bên trong Phase2_Week3/)
python3 Phase2_Week3/plot_batch_gcd.py Phase2_Week3/batch_gcd_bench.csv Phase2_Week3/batch_gcd_scaling.png

# 5. Dọn file đối tượng (.o) và file thực thi — TUYỆT ĐỐI không xóa .csv hay .png
make -C Phase2_Week3 clean
```

---

## 4. Kết quả Kiểm thử Tự động & Toàn vẹn Dữ liệu (`batch_gcd_verify.csv`)

Toàn bộ lệnh `make -C Phase2_Week3 test` chạy sạch **100% PASS (0 lỗi, 0 cảnh báo)** qua 3 tầng kiểm thử:

1. **`bigint_selftest` (100% PASS, 0 failures, ~189 ms):**
   - Kiểm tra các ca biên (`u128` round-trip, aliasing in-place, dịch bit `0..193`, số chia đúng lũy thừa $2^{5119}$), **600 phép nhân & bình phương Karatsuba vs. Schoolbook** (`1..512` limbs, `70.0 ms`), **600 phép chia nhanh Newton-Barrett vs. Knuth D** (`499` lần kích hoạt Newton, `52.8 ms`).
   - **Lỗi gốc đã phát hiện và khắc phục triệt để trong quá trình phát triển:** Ở phiên bản đầu của `u64_mul_karatsuba()`, khi nhân hai số có độ dài bằng nhau và **lẻ** (`an == bn` lẻ, ví dụ `81 × 81` limbs trong bước `a_top * inv`), ta có `b0n = m < b1n = m + 1`, khiến lời gọi `u64_add(sb, b, b0n, b + m, b1n)` làm rơi limb cao nhất `b[2m]` và kéo theo vòng lặp hiệu chỉnh Barrett chạy treo vô hạn. Sau khi chuẩn hóa thứ tự toán hạng `max(b0n, b1n)` và bổ sung giới hạn an toàn cứng (`max 16` bước hiệu chỉnh) cho `bi_divmod_barrett_2n1n()`, bộ selftest được mở rộng kiểm tra chéo trực tiếp với Knuth D tại kích thước **2049/1024 limbs (`1.0 ms`)**, **5001/2500 limbs (`4.0 ms`)** và phép thử gốc $N = 16{,}384$ (**`8192×8192` mul `7.0 ms`, `8192²` sqr `5.8 ms`, `16384/8192` div `27.8 ms`**).
2. **`rsa_pairwise_test` (727/727 PASS, 0 failed):** Khớp 100% kiểm tra nguyên tố `< 1.000.000` (78.498 số nguyên tố) với sàng Eratosthenes, các số giả nguyên tố mạnh, tính tất định theo seed, kiểm chứng bộ khóa lên tới `N = 32.768` và Pairwise GCD + khôi phục $d$.
3. **`batch_gcd_test` (26/26 PASS, 0 failed):** Gồm `bi_run_selftest()`, 9 ca biên thủ công (`n = 0, 1, 2, 3, 5, 7`, toàn khóa an toàn, 1 cặp chung thừa số, cụm 4 khóa, khóa trùng `N_i == N_j`, `{77, 77, 91}` ưu tiên giữ `N_i`, và ca lộ đồng thời cả `p = 61, q = 53` của `N_0 = 3233` xác nhận $R_0 = 0 \Rightarrow f_0 = N_0$ theo Heninger et al. §3.3), cùng kiểm chứng đối chiếu 100% trên 4 tập sinh từ `rsa_dataset_generate()`:

> **Toàn vẹn tệp `Phase2_Week3/batch_gcd_verify.csv`:**
> - **Kích thước & xuống dòng:** `280` bytes | thuần LF (`0` byte CR `\r`, `5` byte LF `\n`) | không chứa thời gian chạy.
> - **SHA-256 (kiểm tra thực tế trên đĩa):** `b5a713c2f88308ea585afd876309fa262e75f22478f2a454bdaf7d761c725290`

| `n_keys` | `seed` | `n_weak_true` | `n_found_euclid` | `n_found_branchless` | `n_found_batch` | `exact_match` | `recovered_verified` | `tree_levels` | `root_bits` |
| ---: | ---: | ---: | ---: | ---: | ---: | :---: | ---: | ---: | ---: |
| 64 | 20261289 | 3 | 3 | 3 | 3 | 1 | 3 | 7 | 4,072 |
| 256 | 20261481 | 13 | 13 | 13 | 13 | 1 | 11 | 9 | 16,281 |
| 1,024 | 20262249 | 51 | 51 | 51 | 51 | 1 | 49 | 11 | 65,136 |
| 2,048 | 20263273 | 102 | 102 | 102 | 102 | 1 | 100 | 12 | 130,248 |

*Giải thích `recovered_verified = n_found_batch - 2` tại `N = 256, 1024, 2048`:* Trong `rsa_dataset_generate()`, mỗi khi số khóa yếu cần cài `weak >= 4` (tại `N = 64` chỉ có `weak = 3 < 4` nên không có khóa trùng), bộ sinh luôn cài đúng **1 cặp khóa trùng hoàn toàn** $N_i = N_j = p \cdot q$. Khi đó cả Pairwise GCD lẫn Batch GCD đều thu được $g_i = N_i$ (tại Batch GCD, $N_i^2 \mid P \Rightarrow R_i = 0 \Rightarrow \gcd(N_i, 0) = N_i$). Vì $f_i = N_i$ không phải thừa số nguyên tố thực sự ($1 < f_i < N_i$), hai khóa trùng này không tách được $(p, q)$ nên `rsa_recover_and_verify()` trả về `0` đúng theo thiết kế, còn **100% các khóa yếu lộ thừa số thực sự** (`3/3`, `11/11`, `49/49`, `100/100`) đều khôi phục thành công $d$ và giải mã đúng $(m^e)^d \equiv m \pmod{N_i}$.

---

## 5. Kết quả Benchmark Tuần 3 & Biểu đồ (`batch_gcd_bench.csv` + `batch_gcd_scaling.png`)

> **Cấu hình máy đo (đọc trực tiếp từ metadata `#` của `Phase2_Week3/batch_gcd_bench.csv`):**
> - **OS / Kiến trúc:** `Windows / x86_64`
> - **CPU Model:** `12th Gen Intel(R) Core(TM) i9-12900H`
> - **Compiler & Build Flags:** `gcc 16.1.0` | `-std=c11 -O3 -Wall -Wextra -D_POSIX_C_SOURCE=200809L`
> - **Cấu hình thực nghiệm:** `weak_ratio = 0.05`, `seed = 20261225 + N`, bộ đo `../Phase2_Week2/timer_portable.h` (`QueryPerformanceCounter`), lấy trung vị qua `5` lượt (`N <= 2048`), `3` lượt (`N = 4096..8192`) và `1` lượt sau warm-up (`N >= 10000`). Khớp 100% `factors_out[]` giữa 3 thuật toán tại mọi `N` kiểm chứng.

| `N` | Khóa yếu | `root_bits` | Số tầng | Euclid (ms) | Branchless (ms) | **Batch Tổng (ms)** | Product (ms) | Remainder (ms) | Leaf (ms) | Speedup vs Euclid | Speedup vs Branchless |
| ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | :---: | :---: |
| 256 | 13 | 16,281 | 9 | 7.326 | 3.336 | **0.670** | 0.052 | 0.583 | 0.030 | **10.93x** | **4.98x** |
| 512 | 26 | 32,572 | 10 | 27.982 | 12.197 | **1.672** | 0.137 | 1.452 | 0.058 | **16.74x** | **7.30x** |
| 1,024 | 51 | 65,136 | 11 | 125.483 | 55.011 | **5.172** | 0.375 | 4.614 | 0.131 | **24.26x** | **10.64x** |
| 2,048 | 102 | 130,248 | 12 | 512.617 | 226.997 | **15.856** | 1.001 | 14.514 | 0.280 | **32.33x** | **14.32x** |
| 4,096 | 205 | 260,523 | 13 | 1,969.821 | 812.245 | **41.610** | 2.330 | 38.622 | 0.490 | **47.34x** | **19.52x** |
| 8,192 | 410 | 521,015 | 14 | 7,619.677 | 3,305.282 | **118.100** | 6.641 | 110.267 | 0.970 | **64.52x** | **27.99x** |
| 10,000 | 500 | 636,046 | 15 | 12,220.894 | 5,419.487 | **166.931** | 10.883 | 154.576 | 1.173 | **73.21x** | **32.47x** |
| 16,384 | 819 | 1,042,101 | 15 | 30,427.032 | 13,087.242 | **343.561** | 18.083 | 322.935 | 2.063 | **88.56x** | **38.09x** |
| 32,768 | 1,638 | 2,084,219 | 16 | NA | NA | **1,202.107** | 65.219 | 1,130.526 | 5.311 | NA | NA |

![Biểu đồ mở rộng quy mô Batch GCD vs Pairwise](batch_gcd_scaling.png)

*Chú thích biểu đồ (`plot_batch_gcd.py`):* Khung trái vẽ thời gian chạy theo số khóa $N$ trên hệ trục **log₂–log₁₀** kèm độ dốc hồi quy bình phương tối thiểu cho 3 đường: *Từng cặp, Euclid* ($\sim N^{2.01}$, `30.43 s` tại $N=16{,}384$), *Từng cặp, bỏ rẽ nhánh* ($\sim N^{2.00}$, `13.09 s` tại $N=16{,}384$) và *Batch GCD* ($\sim N^{1.53}$, `1.20 s` tại $N=32{,}768$). Khung phải vẽ tỷ lệ tăng tốc tuyến tính theo $\log_2 N$ của Batch GCD so với Euclid từng cặp (`88.6 lần` tại $N=16{,}384$) và so với bỏ rẽ nhánh từng cặp (`38.1 lần` tại $N=16{,}384$).

**Phân tích học thuật 3 điểm chính:**
1. **Điểm cắt hiệu năng & bước nhảy đột phá ở quy mô lớn:** Ngay tại mốc nhỏ nhất `N = 256`, Batch GCD (`0.670 ms`) đã vượt xa Euclid (**10.93x**) lẫn Branchless (**4.98x**) — chứng tỏ điểm cắt thực tế (crossover point) nằm rất sớm dưới `N = 256`. Tại `N = 16,384` (tích gốc ~1.04 triệu bit), Batch GCD chỉ tốn **0.34 giây** so với **30.43 giây** của Euclid (**88.56x**) và **13.09 giây** của Branchless (**38.09x**). Tại `N = 32,768` (tích gốc **2.08 triệu bit**), Batch GCD hoàn tất toàn bộ trong **1.20 giây** (trong khi ngoại suy $O(N^2)$ cho Euclid cần ~122 giây).
2. **Hệ số tăng khi gấp đôi $N$ & hiệu ứng bộ nhớ đệm:** Khi tăng gấp đôi $N$ qua các mốc `4096 -> 8192 -> 16384`:
   - Pairwise tăng đúng chuẩn bậc hai $O(N^2)$: Euclid tăng `3.87x -> 3.99x` (lý thuyết $4.00\times$); hồi quy toàn miền cho bậc $N^{2.01}$ và $N^{2.00}$.
   - Batch GCD tăng `2.84x -> 2.91x`, khớp rất sát hệ số lý thuyết của phép nhân Karatsuba $2^{\log_2 3} = 2^{1.585} \approx 3.00\times$ (độ dốc hồi quy toàn miền $\sim N^{1.53}$). Từ `16384 -> 32768`, tỷ lệ nhích lên `3.50x` do kích thước các tầng trên của Product/Remainder Tree cùng bộ nhớ đệm trung gian Karatsuba/Newton bắt đầu vượt dung lượng cache L2/L3.
3. **Phân rã chi phí 3 pha của Batch GCD:** **Remainder Tree chiếm ~93–94%** tổng thời gian chạy (ví dụ ở `N = 32,768`: `1,130.5 ms / 1,202.1 ms = 94.0%`) vì mỗi nút con phải tính bình phương $P_c^2$ rồi thực hiện phép chia lấy dư Newton-Barrett; **Product Tree chỉ chiếm ~5–6%** (`65.2 ms`, `5.4%`) và **Leaf Binary GCD chiếm < 1%** (`5.3 ms`, `0.44%`), khớp hoàn toàn với phân tích trong Heninger et al. (2012).

---

## 6. Đối chiếu Tái lập trên Ubuntu WSL2 cho Cả 3 Tuần (`ubuntu_wsl2/`)

Toàn bộ các bài thực nghiệm của cả 3 tuần đã được đồng đội biên dịch và chạy tái lập độc lập trên môi trường Linux (Ubuntu 24.04 trong WSL2), lưu toàn bộ dữ liệu gốc trong `Phase2_Week3/ubuntu_wsl2/`.

> **Cấu hình môi trường & điều kiện đo Ubuntu WSL2 (Hoàng Minh Hiếu – đối chiếu từ metadata `#` trong `ubuntu_wsl2/*.csv` và thông số máy đo thực tế):**
> - **CPU:** `13th Gen Intel(R) Core(TM) i5-13450HX (10C/16T)`
> - **OS / Kiến trúc:** `Ubuntu 24.04.5 LTS trong WSL2, kernel 6.6.87.2, trên Windows 11 Home` (`Linux / x86_64`)
> - **Compiler & Build Flags:** `gcc (Ubuntu 13.3.0-6ubuntu2~24.04.2) 13.3.0` | `-std=c11 -O3 -Wall -Wextra -D_POSIX_C_SOURCE=200809L`
> - **Timer:** `clock_gettime(CLOCK_MONOTONIC)` (ns) & `rdtsc+lfence` (ticks) qua `timer_portable.h`
> - **Điều kiện đo:** Đo 5 lượt, lưu kết quả lượt 2; có vài ứng dụng chạy nền (tải CPU toàn máy khoảng 20–30%); đối với Tuần 3, độ lệch tối đa giữa các lượt đo là 4,3%.

### 6a. Đối chiếu trực tiếp Windows (`i9-12900H`) vs. Ubuntu WSL2 (`i5-13450HX`) — Tuần 3 (`batch_gcd_bench.csv`)

| `N` | Win Euclid (ms) | Win Branchless (ms) | Win Batch (ms) | Win Speedup (Euc / Brl) | Ubuntu Euclid (ms) | Ubuntu Branchless (ms) | Ubuntu Batch (ms) | Ubuntu Speedup (Euc / Brl) |
| ---: | ---: | ---: | ---: | :---: | ---: | ---: | ---: | :---: |
| 256 | 7.326 | 3.336 | 0.670 | 10.93x / 4.98x | 5.295 | 2.504 | 0.382 | 13.88x / 6.56x |
| 1,024 | 125.483 | 55.011 | 5.172 | 24.26x / 10.64x | 86.048 | 40.914 | 3.215 | 26.77x / 12.73x |
| 4,096 | 1,969.821 | 812.245 | 41.610 | 47.34x / 19.52x | 1,384.439 | 661.283 | 30.500 | 45.39x / 21.68x |
| 10,000 | 12,220.894 | 5,419.487 | 166.931 | 73.21x / 32.47x | 8,241.223 | 3,994.791 | 131.349 | 62.74x / 30.41x |
| 16,384 | 30,427.032 | 13,087.242 | 343.561 | **88.56x / 38.09x** | 22,177.455 | 10,654.613 | 260.615 | **85.10x / 40.88x** |
| 32,768 | NA | NA | **1,202.107** | NA | NA | NA | **794.066** | NA |

*Nhận xét:* Trên Ubuntu WSL2 (`gcc 13.3.0`, `i5-13450HX`), quy luật tăng tốc lặp lại hoàn toàn nhất quán: tại `N = 16,384`, Batch GCD nhanh hơn Euclid **85.10x** và nhanh hơn Branchless **40.88x** (gần sát `88.56x / 38.09x` trên Windows `i9-12900H`), và hoàn tất `N = 32,768` chỉ trong **0.794 giây** (Product `45.7 ms`, Remainder `745.3 ms` ≈ 93.9%, Leaf `2.8 ms`).

### 6b. Tóm tắt tái lập Tuần 1 & Tuần 2 trên Ubuntu WSL2 (`gcc 13.3.0`, `i5-13450HX`)

| Tuần & Nguồn CSV (`ubuntu_wsl2/`) | Phép đo / Tập dữ liệu tiêu biểu | Kết quả chính trên Ubuntu WSL2 (`gcc 13.3.0`) | Tính nhất quán với kết quả Windows |
| :--- | :--- | :--- | :--- |
| **Tuần 1** — `week1_bench.csv` *(trung vị 5 lượt)* | 32-bit `random` / `fibonacci`<br>64-bit `random` / `fibonacci` | 32-bit `random`: Euclid `49.04 ns` vs Binary `167.44 ns` (`0.29x`)<br>32-bit `fibonacci`: Euclid `126.23 ns` vs Binary `39.16 ns` (`3.22x`)<br>64-bit `random`: Euclid `136.87 ns` vs Binary `340.89 ns` (`0.40x`)<br>64-bit `fibonacci`: Euclid `364.42 ns` vs Binary `75.51 ns` (`4.83x`) | Tái lập nguyên vẹn hiện tượng Binary `naive` thua Euclid trên `random`/`coprime` và thắng mạnh trên `fibonacci`. |
| **Tuần 2** — `pornin_bench_summary.csv` *(Pornin 2020 §3)* | Nghịch đảo $\mathbb{F}_{2^{255}-19}$ (`rdtsc+lfence`, `CHAIN=100`) | `pornin_opt`: `4,149.75` ticks (`1,589.59 ns`, `1.000x`)<br>`flt_5x51`: `6,389.93` ticks (`2,447.60 ns`, **`1.5398x`**)<br>`flt` (4×64): `12,117.25` ticks (`4,640.98 ns`, `2.9200x`)<br>`classic_ebgcd`: `17,121.14` ticks (`6,557.98 ns`, **`4.1258x`**) | Khớp rất sát tỷ lệ bài báo `1.467x` (`+4.9%`) và máy Hoàng `1.4387x`; `classic/pornin` đạt `4.13x`. |
| **Tuần 2** — `gcd_ctz_bench_O3.csv` *(5 biến thể, `-O3`)* | 64-bit `random` / `coprime` / `fibonacci` *(cùng `O0`/`O2`)* | 64-bit `random`: Euclid `138.50 ns`, `naive` `334.67 ns`, `ctz` `148.62 ns`, `stein_ctz` `145.39 ns`, **`branchless` `78.33 ns` (`1.77x`)**<br>64-bit `coprime`: **`branchless` `78.10 ns` (`1.82x`)**<br>64-bit `fibonacci`: **`ctz` `36.00 ns` (`10.01x`)**, `stein_ctz` `38.01 ns` (`9.48x`) | Xác nhận trên Linux GCC 13.3.0: `branchless` thắng rõ Euclid trên `random`/`coprime` (`1.77x–1.82x`), `ctz` đạt `10.01x` trên `fibonacci`. |
| **Tuần 2** — `gcd_repeat_pairs.csv` *(64-bit, `1000` vs `10` cặp lặp)* | Khảo sát ảnh hưởng bộ dự đoán nhánh (branch predictor) | Khi giảm từ `1000` xuống `10` cặp lặp: `naive` tụt mạnh `338.96 -> 70.65 ns`, `ctz` `148.29 -> 36.04 ns`, `stein_ctz` `140.74 -> 36.98 ns`; trong khi **`branchless` gần như bất biến (`78.99 -> 78.27 ns`)**. | Chứng minh trực tiếp bằng thực nghiệm rằng nhánh khó đoán là nguyên nhân chính khiến `naive`/`ctz` chậm trên dữ liệu ngẫu nhiên. |

---

## 7. Bảng Khai báo Sử dụng AI Chi tiết theo Từng File (`Phase2_Week3/`)

| Tên file | Thành viên phụ trách | Công cụ AI sử dụng | Phần công việc AI hỗ trợ | Phần sinh viên tự kiểm chứng, hiệu chỉnh & chịu trách nhiệm |
| :--- | :---: | :--- | :--- | :--- |
| `bigint.h`, `bigint.c` | Nguyễn Đức Hoàng (`25110022`) | Gemini / Google Antigravity | Hỗ trợ thiết kế khung cấu trúc `bigint_t` base $2^{64}$, cài đặt Karatsuba (`u64_mul_karatsuba`, `u64_sqr_karatsuba`), Knuth Algorithm D và chia nhanh đệ quy Newton-Raphson/Barrett. | Chẩn đoán lỗi treo vô hạn ở `N = 2048` do `b0n < b1n` khi độ dài limb lẻ trong Karatsuba, sửa logic cộng `sb = b0 + b1`, đặt giới hạn an toàn vòng hiệu chỉnh Barrett, và mở rộng `bi_run_selftest()` kiểm chứng 600+ phép thử + chia 1024/2500/8192 limbs đạt 0 lỗi, 0 cảnh báo. |
| `batch_gcd.h`, `batch_gcd.c` | Nguyễn Đức Hoàng (`25110022`) | Gemini / Google Antigravity | Gợi ý cài đặt Product Tree, Remainder Tree giải phóng tầng sớm (`eager free`), tối ưu nút lẻ đơn con và bước lá `gcd_u64_ctz`. | Đối chiếu khớp 100% quy ước `factors_out[i]` với `pairwise_gcd.h` của Hiếu (kể cả ca `R_i == 0` cho khóa trùng & lộ đồng thời cả `p, q`), kiểm tra quản lý bộ nhớ sạch mọi nhánh lỗi OOM. |
| `batch_gcd_test.c`, `batch_gcd_verify.csv` | Nguyễn Đức Hoàng (`25110022`) | Gemini / Google Antigravity | Hỗ trợ viết khung 9 ca biên thủ công, vòng đối chiếu 3 thuật toán và xuất CSV tất định chế độ `"wb"`. | Tự kiểm tra kịch bản lộ 2 thừa số của `N = 3233 = 61*53`, chạy `make test` xác minh 26/26 PASS, 100% khôi phục RSA và xác nhận SHA-256 (`0 CR`, thuần LF) trên đĩa. |
| `batch_gcd_bench.c`, `batch_gcd_bench.csv` | Nguyễn Đức Hoàng (`25110022`) | Gemini / Google Antigravity | Hỗ trợ viết chương trình đo quy mô `N = 256..32768`, tích hợp `../Phase2_Week2/timer_portable.h` và tự động đọc chuỗi CPU qua `<cpuid.h>`. | Chạy thực nghiệm trên i9-12900H, xác minh 0 sai lệch trên mọi `N`, kiểm tra điểm cắt hiệu năng, độ dốc Karatsuba và tỷ trọng 3 pha trong CSV đầu ra. |
| `Makefile` | Nguyễn Đức Hoàng (`25110022`) | Gemini / Google Antigravity | Gợi ý cấu trúc đa nền tảng Windows/Linux (`EXE := .exe` vs `.out` tránh đụng `.PHONY`) và liên kết chéo sang code của Hiếu. | Tự biên dịch kiểm tra `make all`, `make test`, `make bench`, `make clean` đạt 0 lỗi, 0 cảnh báo và xác nhận `clean` không xóa `.csv`/`.png`. |
| `README_week3.md` | Nguyễn Đức Hoàng (`25110022`) | Gemini / Google Antigravity | Hỗ trợ tổng hợp bảng số liệu từ toàn bộ CSV Windows & Ubuntu WSL2, soạn cấu trúc 8 mục và phân tích kỹ thuật. | Tự đối chiếu từng con số với file CSV thực tế trên đĩa, xác minh lại SHA-256 của `batch_gcd_verify.csv` và kiểm tra tính trung thực của toàn bộ trích dẫn cấu hình. |
| `rsa_dataset.h`, `rsa_dataset.c` | Hoàng Minh Hiếu (`25110020`) | Claude Code (Claude Sonnet 5.5) | Giải thích thuật toán Miller-Rabin và cách tạo khóa yếu, viết bản mẫu. | Viết phần sinh số nguyên tố và ghép khóa, chọn tỷ lệ khóa yếu để thử; chạy lại bộ test trên Windows và Ubuntu, đối chiếu kết quả với Batch GCD của Hoàng. |
| `pairwise_gcd.h`, `pairwise_gcd.c` | Hoàng Minh Hiếu (`25110020`) | Claude Code (Claude Sonnet 5.5) | Giải thích cách tìm thừa số chung, viết bản mẫu. | Viết hàm duyệt từng cặp khóa bằng Euclid và bản bỏ rẽ nhánh, so kết quả với bản mẫu; chạy lại bộ test trên Windows và Ubuntu, đối chiếu kết quả với Batch GCD của Hoàng. |
| `rsa_pairwise_test.c` | Hoàng Minh Hiếu (`25110020`) | Claude Code (Claude Sonnet 5.5) | Gợi ý các trường hợp dễ sai, viết bộ test mẫu. | Tính tay một số khóa nhỏ và bổ sung vào bộ test; chạy kiểm chứng trên cả Windows và Ubuntu. |
| `plot_batch_gcd.py`, `batch_gcd_scaling.png` | Hoàng Minh Hiếu (`25110020`) | Claude Code (Claude Sonnet 5.5) | Hướng dẫn thang đo log-log, viết script mẫu. | Tinh chỉnh biểu đồ, đối chiếu lại từng số liệu với file CSV và viết nhận xét. |
| `REPORT_OUTLINE.md` | Hoàng Minh Hiếu (`25110020`) | Claude Code (Claude Sonnet 5.5) | Gợi ý bố cục, soạn bản nháp. | Chỉnh sửa dàn ý chi tiết và chốt phân công báo cáo với Hoàng. |
| `ubuntu_wsl2/*.csv` *(7 file dữ liệu thực nghiệm)* | Hoàng Minh Hiếu (`25110020`) | Không dùng AI *(dữ liệu sinh tự động từ mã nguồn)* | Không có — xuất trực tiếp từ chương trình C biên dịch bằng `gcc 13.3.0` trên Ubuntu 24.04 WSL2. | Hiếu trực tiếp biên dịch, chạy tái lập cả 3 tuần trên Ubuntu WSL2 (`i5-13450HX`) và lưu bộ CSV gốc để đối chiếu đa nền tảng. |

---

## 8. Tài liệu Tham khảo

1. **Nadia Heninger, Zakir Durumeric, Eric Wustrow, and J. Alex Halderman (2012)**, *"Mining Your Ps and Qs: Detection of Widespread Weak Keys in Network Devices"*, Proceedings of the 21st USENIX Security Symposium (USENIX Security '12), pp. 205–220. URL: https://factorable.net/paper.html
2. **Daniel J. Bernstein (2004)**, *"How to find smooth parts of integers"*, Technical Report (giới thiệu thuật toán Product Tree + Remainder Tree tính đồng loạt $\gcd(N_i, \prod_{j \ne i} N_j)$ trong thời gian gần tuyến tính). URL: https://cr.yp.to/factorization/smoothparts-20040510.pdf
3. **Thomas Pornin (2020)**, *"Optimized Binary GCD for Modular Inversion"*, IACR Cryptology ePrint Archive, Report 2020/972. URL: https://eprint.iacr.org/2020/972

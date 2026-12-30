# DSA Project – GCD Algorithms: Euclidean vs. Binary GCD

- **Môn học:** Cấu trúc dữ liệu và Giải thuật – Lớp `DASA240179E_01FIE`
- **Giảng viên hướng dẫn:** Huỳnh Xuân Phụng
- **Nhóm thực hiện (Vòng 2):**
  - **Hoàng Minh Hiếu** – MSSV: `25110020` (`25110020@student.hcmute.edu.vn`)
  - **Nguyễn Đức Hoàng** – MSSV: `25110022` (`25110022@student.hcmute.edu.vn`)
- **Kế thừa mã nguồn Vòng 1:** Nhóm làm tiếp từ đồ án Vòng 1 của **Trương Ngọc Lâm** (`25110034`) và **Huỳnh Đức Gia Lạc** (`25110033`), repo gốc: https://github.com/lamtn2910/DSA-Project---TruongNgocLam-25110034---HuynhDucGiaLac-25110033- (toàn bộ mã nguồn Vòng 1 được giữ nguyên trong thư mục `round1_baseline/`).

---

## 1. Cấu trúc Dự án & Điều hướng Nhanh

| Thư mục | Nội dung chính | Báo cáo / Tài liệu chính |
| :--- | :--- | :--- |
| `round1_baseline/` | Mã nguồn gốc Vòng 1 (giữ nguyên để đối chiếu hai lỗi `rand()` 15-bit trên Windows và `clock()` độ phân giải 1 ms). | — |
| `Phase2_Week1/` | Chuẩn hóa Euclid & Binary GCD 32/64-bit (`xorshift64*`), kiểm chứng Định lý Lamé (`lame_verify.c`), đếm phép toán mức bit (`bit_accounting.c`), Extended GCD 64-bit + RSA/Diophantine (`extended_gcd.c`), benchmark nền (`bench.c`). | Phần hướng dẫn Tuần 1 bên dưới |
| `Phase2_Week2/` | Tối ưu Binary GCD bằng `ctz` và bỏ rẽ nhánh (`gcd_ctz_bench.c`), phép thử lặp cặp (`--repeat`), biểu đồ Định lý Lamé (`plot_lame.py`), và tái lập bài báo **Thomas Pornin (2020)** (`pornin_25519.c`, `pornin_test.c`, `pornin_bench.c`). | [Phase2_Week2/README_week2.md](Phase2_Week2/README_week2.md) |
| `Phase2_Week3/` | Cài đặt **Batch GCD** (Bernstein 2004 / Heninger et al. 2012) săn khóa RSA 64-bit dùng chung thừa số bằng thư viện số lớn thuần C11 (`bigint.c`, `batch_gcd.c`) đối chiếu Pairwise $O(N^2)$ (`pairwise_gcd.c`), biểu đồ quy mô và dữ liệu tái lập trên Ubuntu WSL2 (`ubuntu_wsl2/`). | [Phase2_Week3/README_week3.md](Phase2_Week3/README_week3.md)<br>[Phase2_Week3/REPORT_OUTLINE.md](Phase2_Week3/REPORT_OUTLINE.md) |
| `Phase2_Week4/` | Báo cáo tổng hợp cuối kỳ (Deliverable chính) và nhật ký giờ công Tuần 4. | [Phase2_Week4/report_final.md](Phase2_Week4/report_final.md)<br>[Phase2_Week4/WORK_LOG.md](Phase2_Week4/WORK_LOG.md) |

---

## 2. Tóm tắt 5 Yêu cầu Đề tài & Kết quả Kiểm chứng Cốt lõi

| Yêu cầu | Mô tả | Mã nguồn chính | Kết quả thực nghiệm & kiểm chứng chính |
| :---: | :--- | :--- | :--- |
| **1** | Kiểm chứng Định lý Lamé & đồ thị số bước theo số bit | `Phase2_Week1/lame_verify.c`<br>`Phase2_Week2/plot_lame.py` | **0 vi phạm** trên Fibonacci 32-bit ($n=2..46$, tối đa 45 bước), 64-bit ($n=2..92$, tối đa **91 bước**, khớp dấu `=` cận $\lfloor\log_\varphi b\rfloor+1$ 91/91 ca), vét cạn $1 \le b \le a \le 2000$ (2.001.000 cặp, worst `(1597, 987)` = 15 bước) và 100.000 cặp ngẫu nhiên 64-bit (tối đa **60 bước**, trung bình ~37 bước). |
| **2** | Đếm chi tiết phép toán mức bit (32/64-bit, 4 tập dữ liệu) | `Phase2_Week1/bit_accounting.c` | Khớp GCD **8.000/8.000 (100%)**. Trên 64-bit `random`: Euclid trung bình **37,54** phép `%` (`76,08` tổng phép), Binary `naive` cần **88,31** `>>`, **44,68** `-`, **134,65** `&`, **23,82** `swap` (**519,48** tổng phép toán, tỷ lệ `13,84x` so với `%` của Euclid). |
| **3** | Extended GCD 64-bit có dấu, kiểm chứng Bézout & ứng dụng | `Phase2_Week1/extended_gcd.c` | **1.034/1.034 PASS** (bản lặp = đệ quy, Bézout xác minh trên `__int128`): 17 ca mẫu, 8 ca nghịch đảo modulo (gồm RSA $e=65537$ 64-bit có mã hóa/giải mã khép kín), 9 ca Diophantine tuyến tính, và 1.000 stress test 64-bit có dấu. |
| **4** | Tái lập bài báo **Pornin (2020)** (ePrint 2020/972) + tối ưu `ctz`/branchless | `Phase2_Week2/pornin_25519.c`<br>`Phase2_Week2/pornin_test.c`<br>`Phase2_Week2/pornin_bench.c`<br>`Phase2_Week2/gcd_ctz_bench.c` | Kiểm chứng 255-bit (10 ca cố định + 10.000 ca ngẫu nhiên) và 64-bit hợp số lẻ (12.034 ca) **100% PASS**, **0 vi phạm** Phụ lục A (`pornin_proof_verify.csv`). Tỷ lệ `FLT(5x51) / Pornin`: bài báo **`1,467x`**, Windows Hoàng **`1,4387x`** (`-2,0%`), Windows Hiếu **`1,5415x`**, Ubuntu WSL2 **`1,5398x`**. Binary `branchless` đạt **`1,77x–2,02x`** so với Euclid 64-bit `random` (`-O3`). |
| **5** | Batch GCD săn khóa RSA yếu quy mô lớn (Heninger et al. 2012) | `Phase2_Week3/bigint.c`<br>`Phase2_Week3/batch_gcd.c`<br>`Phase2_Week3/pairwise_gcd.c`<br>`Phase2_Week3/batch_gcd_bench.c` | `bigint_selftest` 100% PASS, `rsa_pairwise_test` 727/727 PASS, `batch_gcd_test` 26/26 PASS (`batch_gcd_verify.csv` SHA-256: `b5a713c2f88308ea585afd876309fa262e75f22478f2a454bdaf7d761c725290`). Tại `N = 16.384`: Batch GCD đạt **`0,34 s`** trên Windows (**`88,56x`** Euclid / **`38,09x`** Branchless) và **`0,26 s`** trên Ubuntu WSL2 (**`85,10x`** / **`40,88x`**); tại `N = 32.768` (~2,08 triệu bit): **`1,20 s`** (Windows) và **`0,79 s`** (Ubuntu WSL2). |

---

## 3. Hướng dẫn Biên dịch & Tái lập Nhanh (Windows & Ubuntu/Linux)

Toàn bộ mã nguồn Tuần 2 và Tuần 3 biên dịch sạch **0 lỗi, 0 cảnh báo** bằng `-std=c11 -O3 -Wall -Wextra -D_POSIX_C_SOURCE=200809L` trên cả **Windows (MinGW-w64 / w64devkit GCC 16)** và **Ubuntu 24.04 Linux (GCC 13.3.0)**.

### Tuần 1 (`Phase2_Week1/`)
Gồm: `gcd.c` (Euclid & Binary GCD 32/64-bit), `inputs.c` (`xorshift64*` và 4 tập `random`, `coprime`, `structured`, `fibonacci`), `test_gcd.c`, `rand_range.c`, `bench.c`, `lame_verify.c`, `bit_accounting.c`, `extended_gcd.c`.

```bash
cd Phase2_Week1

# Kiểm thử đúng đắn & kiểm tra lỗi rand() vòng 1
gcc -O2 -Wall -o test_gcd test_gcd.c gcd.c inputs.c && ./test_gcd
gcc -O2 -Wall -o rand_range rand_range.c && ./rand_range

# Benchmark Tuần 1 (-> week1_bench.csv)
gcc -O2 -Wall -o bench bench.c gcd.c inputs.c && ./bench
# Lưu ý trên Windows với CPU Intel hybrid (P-core/E-core), ghim 1 nhân P-core:
# cmd /c "start /affinity 4 /wait /b bench.exe"

# 3 module yêu cầu 1–3 (-> lame_verify.csv, bit_accounting_summary.csv, extended_gcd_results.csv)
gcc -O2 -Wall -o lame_verify lame_verify.c gcd.c inputs.c -lm && ./lame_verify
gcc -O2 -Wall -o bit_accounting bit_accounting.c gcd.c inputs.c && ./bit_accounting
gcc -O2 -Wall -o extended_gcd extended_gcd.c gcd.c inputs.c && ./extended_gcd
```

*(Trên Windows PowerShell, có thể thêm hậu tố `.exe` và chạy bằng `.\test_gcd.exe`, `.\lame_verify.exe`, `.\bit_accounting.exe`, `.\extended_gcd.exe`.)*

### Tuần 2 (`Phase2_Week2/`)
```bash
cd Phase2_Week2

# Biên dịch toàn bộ, chạy kiểm thử Pornin + Phụ lục A (-> pornin_proof_verify.csv)
make all
make test

# Chạy benchmark Pornin (2020) §3 (-> pornin_bench_summary.csv)
make bench

# Chạy benchmark 4/5 biến thể GCD ở 3 mức -O0, -O2, -O3 (-> gcd_ctz_bench_O*.csv)
make bench-ctz

# Tái tạo biểu đồ Định lý Lamé (-> lame_steps_vs_bits.png)
python3 plot_lame.py   # trên Windows có thể dùng `python plot_lame.py`
```

### Tuần 3 (`Phase2_Week3/`)
```bash
# Biên dịch, chạy toàn bộ 3 bộ test (bigint_selftest, rsa_pairwise_test, batch_gcd_test) & benchmark
make -C Phase2_Week3 all
make -C Phase2_Week3 test
make -C Phase2_Week3 bench

# Kiểm tra mã băm SHA-256 của file kiểm chứng tất định (trùng byte-for-byte Windows/Linux)
sha256sum Phase2_Week3/batch_gcd_verify.csv
# (Windows PowerShell: Get-FileHash Phase2_Week3\batch_gcd_verify.csv -Algorithm SHA256)
# Kết quả chuẩn: b5a713c2f88308ea585afd876309fa262e75f22478f2a454bdaf7d761c725290

# Tái tạo biểu đồ mở rộng quy mô Batch GCD vs Pairwise (-> batch_gcd_scaling.png)
python3 Phase2_Week3/plot_batch_gcd.py Phase2_Week3/batch_gcd_bench.csv Phase2_Week3/batch_gcd_scaling.png
```

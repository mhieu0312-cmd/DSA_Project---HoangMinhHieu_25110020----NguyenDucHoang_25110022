## Tuần 2

Repo: https://github.com/mhieu0312-cmd/DSA_Project---HoangMinhHieu_25110020----NguyenDucHoang_25110022 (folder `Phase2_Week2`, chi tiết trong `README_week2.md`)

Tuần này làm yêu cầu 4: chọn một bài báo về GCD trên phần cứng hiện đại, đo lại một kết quả và so sánh. Bài được chọn là Pornin (2020), "Optimized Binary GCD for Modular Inversion". Ngoài ra đo thêm các bản Binary GCD nhanh hơn để giải thích kết quả tuần 1.

### Đã làm
- Cài đặt 3 cách tính nghịch đảo modulo 2^255 - 19: FLT (định lý Fermat nhỏ), Binary GCD mở rộng thường (Algorithm 1) và bản tối ưu của Pornin (Algorithm 2). Commit `c1461f4`.
- Test: 10.000 số ngẫu nhiên 255-bit và 12.034 ca 64-bit đều đúng. Tính chất ở Phụ lục A của bài báo (mỗi vòng ngoài giảm ít nhất k - 1 bit) không bị vi phạm lần nào. Commit `939819e`.
- Đo lại theo cách của bài báo: 100 lần nghịch đảo nối tiếp, đo 2000 lần, bỏ 1000 lần đầu, lấy median. Commit `55159c9`, `5f8c87d` (máy Hiếu), `d869b40` (máy Hoàng).
- So Euclid với các bản Binary GCD (dịch từng bit, dùng `ctz`, bỏ rẽ nhánh) ở `-O0`, `-O2`, `-O3`, có cả hàm `gcd_stein_ctz` của Hiếu. Commit `692f7e0`, `c040617`, `ed699f7`.
- Thử xem cặp số lặp lại có làm kết quả nhanh hơn không. Commit `27a2dd6`.
- Gộp Makefile và viết README. Commit `a4646c4`, `c7acab4`, `5be2113`.

### Máy đo

| | Hiếu | Hoàng |
|---|---|---|
| CPU | Intel Core i5-13450HX | Intel Core i9-12900H |
| Hệ điều hành | Windows 11 64-bit | Windows 64-bit |
| Trình biên dịch | gcc 16.2.0 | gcc 16.1.0 |

Cả hai máy đều không tắt TurboBoost.

### Kết quả 1: so với bài báo Pornin
Thời gian 1 lần nghịch đảo (ns), `-O3`:

| | Máy Hiếu | Máy Hoàng |
|---|---|---|
| Pornin (Algorithm 2) | 1636 | 2428 |
| FLT, số chia 5 mảnh 51 bit | 2523 | 3494 |
| FLT, số chia 4 mảnh 64 bit | 4621 | 6644 |
| Binary GCD thường (Algorithm 1) | 5629 | 8901 |

Tỷ lệ FLT / Pornin:

| | Tỷ lệ | Lệch so với bài báo |
|---|---|---|
| Bài báo (9175 / 6253 chu kỳ) | 1.467 | |
| Máy Hiếu | 1.54 | +5% |
| Máy Hoàng | 1.44 | -2% |

- Kết quả đồng ý với bài báo: cách của Pornin nhanh hơn FLT, tỷ lệ khá gần.
- Chỉ so tỷ lệ, không so số chu kỳ, vì khác máy và code cũng khác: bài báo dùng hợp ngữ và tắt TurboBoost, còn nhóm viết C.
- Tỷ lệ phụ thuộc nhiều vào cách viết phép nhân. Lúc đầu dùng FLT 4 mảnh thì ra tới 2.82 lần trên máy Hiếu. Đổi sang 5 mảnh 51 bit thì FLT nhanh hơn gần gấp đôi và tỷ lệ mới về gần bài báo.

### Kết quả 2: Euclid và các bản Binary GCD
Thời gian 1 lần gọi (ns), máy Hiếu, `-O3`:

| | Euclid | Binary dịch từng bit | ctz (bản mẫu) | ctz (Hiếu viết) | Bỏ rẽ nhánh |
|---|---|---|---|---|---|
| random 32-bit | 46 | 182 | 65 | 64 | 39 |
| random 64-bit | 148 | 363 | 155 | 158 | 76 |
| fibonacci 32-bit | 131 | 40 | 18 | 17 | 38 |
| fibonacci 64-bit | 400 | 77 | 40 | 42 | 73 |

- Với số random, chỉ dùng `ctz` thì vẫn chưa thắng Euclid. Bỏ thêm rẽ nhánh thì 64-bit nhanh hơn Euclid khoảng 2 lần, 32-bit khoảng 17%.
- Hàm Hiếu viết nhanh ngang bản mẫu `ctz`, vì cùng một thuật toán.
- Lý do có thể là với số random, CPU khó đoán nhánh `if (a > b)` nên hay phải làm lại. Nhóm chưa đo trực tiếp số lần đoán sai.
- Bổ sung cho tuần 1: nhóm Fibonacci chỉ có tối đa 10 cặp lặp lại nên các bản có rẽ nhánh trông nhanh hơn thực tế. Thử với số random 64-bit: khi giảm từ 1000 xuống 10 cặp khác nhau, bản dịch từng bit giảm từ 368 xuống 74 ns, còn bản bỏ rẽ nhánh chỉ từ 78 xuống 67 ns. Bản bỏ rẽ nhánh ít bị ảnh hưởng mà vẫn nhanh hơn Euclid khoảng 5.5 lần trên nhóm Fibonacci 64-bit.

### Chưa làm được
- Yêu cầu 5 (GCD trên dữ liệu lớn) chưa làm, chuyển sang tuần 3.
- Chưa chạy thử trên Ubuntu, mới chạy trên Windows.

### Phân công
- Hiếu: chọn bài báo, phần so sánh các bản Binary GCD, bản đầu của phần đo Pornin, đo trên máy Hiếu.
- Hoàng: cài đặt các thuật toán của Pornin, test, bộ đo thời gian, Makefile, đo trên máy Hoàng, dựng README.

### Sử dụng AI (phần của Hiếu)
Công cụ: Claude Code, Gemini (lập kế hoạch tuần 2). Phần của Hoàng ghi trong mục 6 của `README_week2.md`.

| File | AI hỗ trợ | Bản thân làm |
|---|---|---|
| `gcd_ctz_bench.c` và các file CSV | Hướng dẫn cách dùng `ctz` và bỏ rẽ nhánh; viết bản mẫu và chương trình đo; ghép hàm của Hiếu vào; hỗ trợ kiểm tra và chạy đo. | Học theo bản mẫu, viết hàm `gcd_stein_ctz`, đúng trên 200.289 cặp và nhanh ngang bản mẫu `ctz`. Chọn bản mẫu bỏ rẽ nhánh làm bản tối ưu vì nhanh hơn. Chuẩn bị máy đo, duyệt kết quả. |
| `pornin_bench.c` | Hướng dẫn cách đo theo bài báo; viết bản nháp làm mẫu, gồm FLT 5 mảnh; hỗ trợ tìm nguyên nhân tỷ lệ lệch và chạy đo. | Chọn bài báo, quyết định thêm FLT 5 mảnh. Viết một bản GCD với số vòng cố định. So hai bản, chọn bản mẫu. Duyệt kết quả. |
| `plot_lame.py` | Hướng dẫn cách so với cận Lamé; viết bản nháp làm mẫu và vẽ đồ thị. | Viết một chương trình C vẽ biểu đồ. So hai bản, chọn bản mẫu. Duyệt kết quả. |
| `Makefile` | Hướng dẫn build 3 mức tối ưu; viết nháp phần `bench-ctz`. | Viết một Makefile đơn giản. So hai bản, chọn bản mẫu. |
| Báo cáo này | Soạn bản nháp từ số liệu trong repo. | Đọc, sửa lại và chịu trách nhiệm nội dung. |

### Tuần sau
- Làm yêu cầu 5: dùng GCD rút gọn một tập phân số lớn và đo thời gian.
- Chạy lại toàn bộ trên Ubuntu.

### Tài liệu tham khảo
- T. Pornin (2020), "Optimized Binary GCD for Modular Inversion", IACR ePrint 2020/972, https://eprint.iacr.org/2020/972
- D. Lemire (2013), "Fastest way to compute the greatest common divisor", https://lemire.me/blog/2013/12/26/fastest-way-to-compute-the-greatest-common-divisor/

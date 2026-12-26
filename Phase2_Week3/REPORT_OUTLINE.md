# Dàn ý báo cáo cuối kỳ

Đề tài: GCD Algorithms: Euclidean vs. Binary GCD
Nhóm: Hoàng Minh Hiếu 25110020, Nguyễn Đức Hoàng 25110022

Mỗi mục ghi: nội dung chính, lấy số liệu ở đâu, ai viết. Phân công dưới đây là đề xuất, hai người thống nhất rồi sửa lại.

## Yêu cầu của đề nằm ở đâu

| Yêu cầu | Chương | File chính |
|---|---|---|
| 1. Kiểm chứng định lý Lamé, đồ thị số bước theo số bit | 2 | `Phase2_Week1/lame_verify.c`, `Phase2_Week2/plot_lame.py` |
| 2. Đếm phép toán mức bit, 32/64-bit | 2 | `Phase2_Week1/bit_accounting.c` |
| 3. Extended GCD, ứng dụng, kiểm chứng | 2 | `Phase2_Week1/extended_gcd.c` |
| 4. Đo lại một kết quả của bài báo | 3 | `Phase2_Week2/pornin_bench.c` |
| 5. GCD trên dữ liệu lớn, có đo thời gian | 4 | `Phase2_Week3/batch_gcd.c`, `pairwise_gcd.c` |

Cuối mỗi yêu cầu có một đoạn Self-Explanation: làm gì, vì sao làm vậy, kết quả nói lên điều gì.

## Chương 1. Giới thiệu
- Bài toán GCD, hai cách làm: phép chia (Euclid) và dịch bit, trừ (Binary).
- Nhóm làm tiếp từ code vòng 1 của Trương Ngọc Lâm và Huỳnh Đức Gia Lạc (`round1_baseline`). Nói rõ phần nào là của vòng 1.
- Hai lỗi của vòng 1: `rand()` trên Windows chỉ ra tới 32767 nên số lớn nhất là 42768; `clock()` chỉ chính xác tới 1 ms.
- Câu hỏi chính: khi nào Binary GCD nhanh hơn Euclid?

## Chương 2. Lý thuyết và phần nền (tuần 1)
### 2.1 Hai thuật toán
- Mã giả, ví dụ chạy tay gcd(48, 18) cho cả hai.
- Vì sao đúng: gcd(a, b) = gcd(b, a mod b); gcd(a, b) = gcd(a - b, b).
### 2.2 Độ phức tạp
- Euclid: định lý Lamé, trường hợp xấu nhất là hai số Fibonacci liên tiếp, khoảng 1.44 bước mỗi bit.
- Binary: số bước tỷ lệ với số bit; với số n bit thì tốn O(n^2) phép toán bit.
### 2.3 Kiểm chứng Lamé
- Fibonacci 32/64-bit, vét cạn 1 <= b <= a <= 2000, 100.000 cặp ngẫu nhiên.
- Hình `lame_steps_vs_bits.png`: 64-bit mất 91 bước, cặp ngẫu nhiên trung bình khoảng 37 bước.
### 2.4 Đếm phép toán
- Bảng từ `bit_accounting_summary.csv`. Random 32-bit: Euclid khoảng 19 phép chia, Binary khoảng 43 lần dịch và 22 lần trừ.
### 2.5 Extended GCD
- Hệ số Bezout, nghịch đảo modulo, phương trình Diophantine. Dẫn sang chương 4: dùng lại để tìm khóa bí mật d.
### 2.6 Đo thời gian lần đầu
- 4 loại input: random, coprime, structured, fibonacci (`week1_bench.csv`).
- Kết quả bất ngờ: Binary dịch từng bit chậm hơn Euclid khoảng 4 lần với random 32-bit.

## Chương 3. Tối ưu và so với bài báo (tuần 2)
### 3.1 Vì sao Binary chậm, sửa thế nào
- Dịch từng bit, rồi `ctz`, rồi bỏ rẽ nhánh. Bảng `gcd_ctz_bench_O0/O2/O3.csv`.
- Random 64-bit, `-O3`: Euclid 148 ns, dịch từng bit 363, `ctz` 155, bỏ rẽ nhánh 76.
### 3.2 Phép thử cặp lặp lại
- `gcd_repeat_pairs.csv`: 10 cặp lặp lại làm bản dịch từng bit giảm từ 368 xuống 74 ns, bản bỏ rẽ nhánh chỉ từ 78 xuống 67 ns.
- Vì vậy số đo nhóm Fibonacci của các bản có rẽ nhánh trông nhanh hơn thực tế.
### 3.3 Pornin (2020)
- Ý tưởng: làm 30 bước trên số xấp xỉ 64-bit rồi mới cập nhật số lớn.
- Cách đo giống bài báo. Tỷ lệ FLT / Pornin: bài báo 1.467, máy Hiếu 1.54, máy Hoàng 1.44.
- Khác bài báo: nhóm viết C, không tắt TurboBoost.

## Chương 4. Tìm khóa RSA yếu (tuần 3)
### 4.1 Bài toán
- Hai khóa RSA dùng chung một số nguyên tố thì chỉ cần tính GCD là ra số đó, từ đó tính được khóa bí mật (Heninger và cộng sự, 2012).
- Dữ liệu: khóa 64-bit tự sinh, 5% khóa yếu, có 2 khóa trùng. Ghi rõ đây là mô phỏng, khóa thật dài từ 2048 bit.
### 4.2 Cách 1: tính từng cặp
- n(n-1)/2 lần gọi GCD. Dùng lại Euclid của tuần 1 và bản bỏ rẽ nhánh của tuần 2.
### 4.3 Cách 2: Batch GCD
- Cây tích, cây số dư, rồi GCD ở lá. Vẽ một ví dụ nhỏ 4 khóa tính tay.
- Số lớn tự viết bằng C (`bigint.c`).
### 4.4 Kiểm chứng
- Ba cách cho cùng kết quả (`batch_gcd_verify.csv`).
- Khôi phục d và thử (m^e)^d = m (mod N). Khóa trùng không khôi phục được vì GCD ra chính N.
### 4.5 Kết quả
- Hình `batch_gcd_scaling.png`, bảng `batch_gcd_bench.csv` (máy Hoàng).
- 16.384 khóa: Euclid 30.43 s, bỏ rẽ nhánh 13.09 s, Batch GCD 0.34 s (nhanh hơn 88.6 và 38.1 lần).
- 32.768 khóa: Batch GCD 1.20 s, hai cách kia không đo.
- Độ dốc trên đồ thị log-log: từng cặp khoảng 2.0, Batch GCD khoảng 1.5.
- Hạn chế: từ 10.000 khóa trở lên chỉ đo 1 lần.

## Chương 5. Chạy lại trên nhiều máy
- Bảng cấu hình: máy Hiếu (i5-13450HX, Windows 11, gcc 16.2.0), máy Hoàng (i9-12900H, Windows, gcc 16.1.0), Ubuntu 24.04 trong WSL2 trên máy Hiếu (gcc 13.3.0).
- Các file kết quả không phụ thuộc máy (Lamé, đếm phép toán, Extended GCD, kiểm chứng Pornin) chạy lại trên Ubuntu ra giống hệt.
- Số đo thời gian trên Ubuntu: thư mục `ubuntu_wsl2` (đo 2 lượt, lưu lượt 1). FLT / Pornin 1.54; 16.384 khóa: Batch GCD nhanh hơn Euclid 85.1 lần, nhanh hơn bản bỏ rẽ nhánh 40.9 lần; 32.768 khóa: 0.79 s.

## Chương 6. Kết luận
- Trả lời câu hỏi chính: Binary GCD chỉ thắng khi dùng `ctz` và bỏ rẽ nhánh; bản viết đơn giản thì thua Euclid với số ngẫu nhiên.
- Với dữ liệu lớn, đổi thuật toán (Batch GCD) có lợi hơn nhiều so với tối ưu từng lần gọi GCD: 88.6 lần so với khoảng 2.3 lần.
- Hạn chế: chưa đo trực tiếp số lần CPU đoán sai nhánh; khóa RSA chỉ 64-bit và tự sinh.

## Phụ lục
- A. Cách build và chạy từng tuần.
- B. Khai báo AI theo từng file, lấy từ README mỗi tuần.
- C. Danh sách commit của từng người.
- D. Tài liệu tham khảo: Stein (1967), Lamé (1844), Lemire (2013), Pornin (2020), Bernstein (2004), Heninger và cộng sự (2012).

## Phân công viết (đề xuất)

| Phần | Người viết | Người đọc lại |
|---|---|---|
| Chương 1 | Hiếu | Hoàng |
| 2.1, 2.2, 2.6 | Hiếu | Hoàng |
| 2.3, 2.4, 2.5 | Hoàng | Hiếu |
| 3.1, 3.2 | Hiếu | Hoàng |
| 3.3 | Hoàng | Hiếu |
| 4.1, 4.2 | Hiếu | Hoàng |
| 4.3 | Hoàng | Hiếu |
| 4.4, 4.5 | Cả hai | Cả hai |
| Chương 5 | Hiếu | Hoàng |
| Chương 6, phụ lục | Cả hai | Cả hai |

Self-Explanation của mỗi yêu cầu do người viết mục đó viết.

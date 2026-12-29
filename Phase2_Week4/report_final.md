# Báo cáo cuối kỳ: GCD Algorithms, Euclidean vs. Binary GCD

Môn: Cấu trúc dữ liệu và giải thuật, lớp DASA240179E_01FIE
GVHD: Huỳnh Xuân Phụng
Nhóm: Hoàng Minh Hiếu 25110020, Nguyễn Đức Hoàng 25110022
Repo: https://github.com/mhieu0312-cmd/DSA_Project---HoangMinhHieu_25110020----NguyenDucHoang_25110022

Chỗ có dấu [VIẾT] là phần nhóm viết bằng lời của mình. Số trong các bảng đã lấy từ CSV trong repo. Xóa dòng này khi nộp.

## Tóm tắt
[VIẾT] 5 đến 7 câu, viết sau cùng: bài toán, làm gì, ba kết quả chính, hạn chế.

## 1. Giới thiệu
[VIẾT, Hiếu]
- GCD là gì, dùng ở đâu.
- Nhóm làm tiếp từ code vòng 1 của Trương Ngọc Lâm và Huỳnh Đức Gia Lạc (thư mục `round1_baseline`), có xin phép.
- Hai lỗi của vòng 1: `rand()` trên Windows chỉ ra tới 32767, `clock()` chỉ chính xác tới 1 ms.
- Câu hỏi chính: khi nào Binary GCD nhanh hơn Euclid?

### Yêu cầu nằm ở đâu
| Yêu cầu | Mục | Code |
|---|---|---|
| 1. Định lý Lamé | 2.2 | `Phase2_Week1/lame_verify.c` |
| 2. Đếm phép toán mức bit | 2.3 | `Phase2_Week1/bit_accounting.c` |
| 3. Extended GCD | 2.4 | `Phase2_Week1/extended_gcd.c` |
| 4. Đo lại kết quả bài báo | 3.3 | `Phase2_Week2/pornin_bench.c` |
| 5. GCD trên dữ liệu lớn | 4 | `Phase2_Week3/batch_gcd.c`, `pairwise_gcd.c` |

## 2. Lý thuyết và phần nền
### 2.1 Hai thuật toán và độ phức tạp
[VIẾT, Hiếu] Mã giả, chạy tay gcd(48, 18) bằng cả hai cách, vì sao đúng.

| Thuật toán | Số bước, xấu nhất | Mỗi bước làm gì |
|---|---|---|
| Euclid | khoảng 1,44 bước mỗi bit | 1 phép chia lấy dư |
| Binary | tỷ lệ với số bit | dịch bit, so sánh, trừ |

### 2.2 Yêu cầu 1: định lý Lamé
Kiểm tra trên Fibonacci 32/64-bit, vét cạn 1 <= b <= a <= 2000 và 100.000 cặp ngẫu nhiên. Tất cả đều nằm trong giới hạn.
- Fibonacci 64-bit lớn nhất: 91 bước.
- Cặp ngẫu nhiên 64-bit nhiều bước nhất: 60 bước.

![Số bước Euclid theo số bit](../Phase2_Week2/lame_steps_vs_bits.png)

> **Self-Explanation** ([người viết])
>
> [VIẾT, Hoàng] Vì sao Fibonacci là trường hợp xấu nhất? Con số 1,44 từ đâu ra?

### 2.3 Yêu cầu 2: đếm phép toán
Trung bình mỗi lần gọi, 1000 cặp mỗi nhóm (`bit_accounting_summary.csv`).

| Bit | Nhóm | Euclid: số phép chia | Binary: dịch phải | Binary: trừ | Binary: tổng phép toán |
|---|---|---|---|---|---|
| 32 | random | 18,8 | 43,1 | 22,2 | 259,1 |
| 32 | coprime | 19,2 | 43,4 | 22,7 | 263,5 |
| 32 | structured | 1,3 | 4,0 | 1,0 | 21,8 |
| 32 | fibonacci | 40,6 | 41,6 | 22,1 | 254,1 |
| 64 | random | 37,5 | 88,3 | 44,7 | 519,5 |
| 64 | coprime | 38,0 | 88,9 | 45,2 | 525,0 |
| 64 | structured | 1,3 | 4,1 | 1,0 | 22,1 |
| 64 | fibonacci | 86,6 | 82,6 | 42,4 | 489,9 |

> **Self-Explanation** ([người viết])
>
> [VIẾT, Hoàng] Binary nhiều phép toán hơn hẳn, vậy khi nào nó vẫn có lợi?

### 2.4 Yêu cầu 3: Extended GCD
1034 trường hợp đều đúng, trong đó 1000 trường hợp sinh ngẫu nhiên. Có nghịch đảo modulo và phương trình Diophantine.

> **Self-Explanation** ([người viết])
>
> [VIẾT, Hoàng] Hệ số Bezout là gì, dùng lại ở mục 4 để tính khóa bí mật d như thế nào?

### 2.5 Đo thời gian lần đầu
Trung vị 5 lượt, đơn vị ns, máy Hiếu, `-O2`.

| Bit | Nhóm | Euclid (Windows) | Binary (Windows) | Euclid (Ubuntu) | Binary (Ubuntu) |
|---|---|---|---|---|---|
| 32 | random | 52,2 | 224,3 | 49,0 | 167,4 |
| 32 | coprime | 47,3 | 225,8 | 52,1 | 173,0 |
| 32 | structured | 2,2 | 4,4 | 1,8 | 3,0 |
| 32 | fibonacci | 154,0 | 48,0 | 126,2 | 39,2 |
| 64 | random | 188,7 | 433,8 | 136,9 | 340,9 |
| 64 | coprime | 191,8 | 425,3 | 138,6 | 338,6 |
| 64 | structured | 4,6 | 5,4 | 2,9 | 2,8 |
| 64 | fibonacci | 481,0 | 104,0 | 364,4 | 75,5 |

[VIẾT, Hiếu] Nhận xét: Binary viết đơn giản thua Euclid ở số ngẫu nhiên, thắng ở Fibonacci.

## 3. Tối ưu và so với bài báo
### 3.1 Các phiên bản Binary GCD
Số ngẫu nhiên 64-bit, trung vị, ns, máy Hiếu.

| Phiên bản | Windows `-O0` | Windows `-O2` | Windows `-O3` | Ubuntu `-O3` |
|---|---|---|---|---|
| Euclid | 249 | 150 | 148 | 139 |
| Binary dịch từng bit | 619 | 378 | 363 | 335 |
| Binary dùng `ctz` | 329 | 158 | 155 | 149 |
| Binary `ctz` (hàm của Hiếu) | 283 | 161 | 158 | 145 |
| Binary bỏ rẽ nhánh | 145 | 77 | 76 | 78 |

[VIẾT, Hiếu] `ctz` làm gì, bỏ rẽ nhánh nghĩa là gì, vì sao nhanh hơn.

### 3.2 Phép thử cặp lặp lại
Thời gian trung bình (ns) khi dùng 1000 cặp khác nhau và khi chỉ lặp 10 cặp.

| Phiên bản | Windows, 1000 cặp | Windows, 10 cặp | Ubuntu, 1000 cặp | Ubuntu, 10 cặp |
|---|---|---|---|---|
| Euclid | 154,4 | 103,1 | 137,8 | 93,2 |
| Binary dịch từng bit | 368,5 | 74,3 | 339,0 | 70,6 |
| Binary dùng `ctz` | 158,3 | 40,0 | 148,3 | 36,0 |
| Binary `ctz` (hàm của Hiếu) | 165,2 | 41,0 | 140,7 | 37,0 |
| Binary bỏ rẽ nhánh | 78,5 | 67,4 | 79,0 | 78,3 |

[VIẾT, Hiếu] Vì sao lặp ít cặp thì bản có rẽ nhánh nhanh lên, còn bản bỏ rẽ nhánh gần như giữ nguyên? Lưu ý: đây là suy ra từ thời gian, nhóm chưa đo trực tiếp số lần đoán sai nhánh.

### 3.3 Yêu cầu 4: đo lại kết quả của Pornin (2020)
Nghịch đảo modulo 2^255 - 19, 100 phép nối tiếp, 2000 lượt, bỏ 1000 lượt đầu.

| Nguồn | FLT / Pornin |
|---|---|
| Bài báo | 1,467 |
| Máy Hoàng, Windows | 1,44 |
| Máy Hiếu, Windows | 1,54 |
| Máy Hiếu, Ubuntu | 1,54 |

Khác bài báo: nhóm viết C thường, bài báo dùng hợp ngữ; nhóm không tắt TurboBoost.

> **Self-Explanation** ([người viết])
>
> [VIẾT, Hoàng] Ý tưởng chính của Pornin? Vì sao phải viết FLT kiểu 5x51 thì mới so công bằng?

## 4. Yêu cầu 5: tìm khóa RSA yếu
### 4.1 Bài toán và dữ liệu
Mỗi khóa RSA có số N = p x q, với p và q là hai số nguyên tố bí mật. N được công khai. RSA an toàn vì từ N rất khó tìm ra p và q.

Nhưng nếu hai khóa lỡ dùng chung một số nguyên tố thì chỉ cần tính GCD của hai số N là ra ngay số đó. Heninger và cộng sự (2012) quét các khóa trên Internet và tìm được khóa bí mật RSA của 0,50% máy chủ TLS theo cách này. Nguyên nhân là các máy đó tạo số ngẫu nhiên không đủ tốt nên bị trùng số nguyên tố.

Ví dụ hai khóa 77 và 91. GCD(77, 91) = 7, nên 77 = 7 x 11. Có p và q rồi thì tính được khóa bí mật:
- phi = (7 - 1) x (11 - 1) = 60.
- Lấy e = 7, tìm d sao cho e x d chia 60 dư 1, được d = 43. Bước này dùng Extended GCD ở mục 2.4.
- Thử lại với m = 2: mã hóa ra 2^7 mod 77 = 51, giải mã ra 51^43 mod 77 = 2, đúng số ban đầu.

Dữ liệu của nhóm là khóa tự sinh để mô phỏng (`rsa_dataset.c`):
- N dài 64 bit, p và q là số nguyên tố 32 bit, e = 65537.
- Từ 256 đến 32.768 khóa, trong đó khoảng 5% là khóa yếu.
- Trong các khóa yếu có 2 khóa trùng hoàn toàn để thử trường hợp đặc biệt.
- Biết trước khóa nào yếu nên kiểm tra được chương trình có tìm đúng và đủ không.

Hạn chế: khóa RSA thật dài từ 2048 bit và nhóm không dùng khóa thật. Khóa 64 bit được chọn để dùng lại được các hàm GCD 64 bit của tuần 1 và tuần 2.

### 4.2 Cách 1: tính từng cặp
Cách đơn giản nhất là lấy từng cặp khóa ra tính GCD. Nếu GCD lớn hơn 1 thì hai khóa đó dùng chung một số nguyên tố, và GCD chính là số bị lộ.

Ví dụ với 4 khóa 77 = 7 x 11, 91 = 7 x 13, 221 = 13 x 17, 437 = 19 x 23:

| Cặp | GCD | Kết luận |
|---|---|---|
| 77 và 91 | 7 | cả hai khóa đều yếu |
| 91 và 221 | 13 | cả hai khóa đều yếu |
| 4 cặp còn lại | 1 | không có thừa số chung |

Kết quả ghi lại cho 4 khóa là 7, 13, 13, 0. Số 0 nghĩa là khóa an toàn. Khóa 91 bị lộ cả 7 và 13, chương trình giữ số lớn hơn. Giữ số lớn hơn còn giúp nhận ra khóa trùng: khi hai khóa giống hệt nhau, GCD bằng chính khóa đó nên luôn lớn hơn mọi thừa số.

Với n khóa thì có n(n-1)/2 cặp, nên số lần gọi GCD là O(n^2). Với 16.384 khóa là 134.209.536 cặp. Số khóa tăng gấp đôi thì thời gian tăng khoảng 4 lần: từ 8.192 lên 16.384 khóa, bản Euclid tăng từ 7,6 giây lên 30,4 giây (máy Hoàng).

Nhóm chạy cách này với hai hàm GCD: Euclid của tuần 1 và bản bỏ rẽ nhánh của tuần 2. Bản bỏ rẽ nhánh nhanh hơn khoảng 2,3 lần, nhưng số cặp vẫn giữ nguyên nên thời gian vẫn tăng theo n^2. Muốn nhanh hơn nhiều thì phải đổi thuật toán, đó là Batch GCD ở mục 4.3.

### 4.3 Cách 2: Batch GCD
[VIẾT, Hoàng] Cây tích, cây số dư, GCD ở lá. Vẽ ví dụ 4 khóa.

### 4.4 Kiểm chứng
- Ba cách cho cùng kết quả (`batch_gcd_verify.csv`).
- Từ thừa số tìm được tính lại d rồi thử (m^e)^d = m (mod N).
- Khóa trùng hoàn toàn thì không khôi phục được, vì GCD ra chính N.

### 4.5 Kết quả
Đơn vị ms. Windows là máy Hoàng, Ubuntu là máy Hiếu. Hai máy khác nhau nên không dùng bảng này để so hai hệ điều hành.

| Số khóa | Euclid (Win) | Bỏ rẽ nhánh (Win) | Batch (Win) | Batch nhanh hơn Euclid (Win) | Euclid (Ubuntu) | Bỏ rẽ nhánh (Ubuntu) | Batch (Ubuntu) | Batch nhanh hơn Euclid (Ubuntu) |
|---|---|---|---|---|---|---|---|---|
| 256 | 7 | 3 | 0,7 | 10,9 | 5 | 3 | 0,4 | 13,9 |
| 1.024 | 125 | 55 | 5,2 | 24,3 | 86 | 41 | 3,2 | 26,8 |
| 4.096 | 1.970 | 812 | 41,6 | 47,3 | 1.384 | 661 | 30,5 | 45,4 |
| 8.192 | 7.620 | 3.305 | 118,1 | 64,5 | 5.533 | 2.643 | 87,1 | 63,5 |
| 16.384 | 30.427 | 13.087 | 343,6 | 88,6 | 22.177 | 10.655 | 260,6 | 85,1 |
| 32.768 | không đo | không đo | 1.202,1 | không đo | không đo | không đo | 794,1 | không đo |

![Thời gian Batch GCD theo số khóa](../Phase2_Week3/batch_gcd_scaling.png)

- Trên đồ thị log-log (máy Hoàng), tính từng cặp có độ dốc khoảng 2,0, Batch GCD khoảng 1,5.
- Ở 32.768 khóa (máy Hoàng), cây số dư chiếm 94% thời gian.
- Từ 10.000 khóa trở lên mỗi lượt chỉ đo 1 lần.

> **Self-Explanation** ([người viết])
>
> [VIẾT, cả hai] Vì sao Batch GCD tăng chậm hơn? Vì sao đổi thuật toán có lợi hơn tối ưu từng lần gọi GCD?

## 5. Chạy lại trên nhiều máy
| | Máy Hiếu, Windows | Máy Hiếu, Ubuntu | Máy Hoàng, Windows |
|---|---|---|---|
| CPU | i5-13450HX | i5-13450HX | i9-12900H |
| Hệ điều hành | Windows 11 Home | Ubuntu 24.04.5 trong WSL2 | Windows |
| gcc | 16.2.0 | 13.3.0 | 16.1.0 |

- Ubuntu đo 2 lượt, lưu lượt 1, lúc đo có vài ứng dụng chạy nền. Hai lượt của tuần 3 lệch nhau tối đa 4,3%.
- Bộ test cả 3 tuần đều qua trên Ubuntu.

## 6. Kết luận
[VIẾT, cả hai]
- Trả lời câu hỏi chính ở mục 1.
- Hạn chế: chưa đo trực tiếp số lần đoán sai nhánh; khóa RSA chỉ 64-bit và là dữ liệu mô phỏng.
- Nếu có thêm thời gian thì làm gì.

## 7. Phân công và giờ công
Chi tiết trong `WORK_LOG.md`. Tuần 1 đến 3 không ghi giờ công nên chỉ có mốc commit.

| Người | Việc chính | Giờ tuần 4 |
|---|---|---|
| Hoàng Minh Hiếu | [VIẾT] | |
| Nguyễn Đức Hoàng | [VIẾT] | |

## 8. Khai báo sử dụng AI
Công cụ: Claude Code (Hiếu), Gemini / Google Antigravity (Hoàng). Bảng theo từng file nằm trong README tuần 2 và tuần 3.

| Phần | AI hỗ trợ gì | Nhóm làm gì | Kiểm tra bằng cách nào |
|---|---|---|---|
| Tuần 1 | [VIẾT] | [VIẾT] | [VIẾT] |
| Tuần 2 | [VIẾT, theo README tuần 2] | | |
| Tuần 3, phần Hoàng | [VIẾT, theo README tuần 3] | | |
| Tuần 3, phần Hiếu | [VIẾT, ghi theo đúng code đang có trên repo] | | |
| Đo trên Ubuntu | Claude Code build và chạy chương trình đo | [VIẾT] | Chạy 2 lượt, so hai lượt |
| Báo cáo này | Claude Code tạo khung, điền số từ CSV, viết nháp mục 4.1, 4.2 | [VIẾT] | [VIẾT] |

## 9. Tài liệu tham khảo
1. G. Lamé (1844), Note sur la limite du nombre des divisions dans la recherche du plus grand commun diviseur entre deux nombres entiers, Comptes Rendus 19, 867-870.
2. J. Stein (1967), Computational problems associated with Racah algebra, Journal of Computational Physics 1(3), 397-405.
3. D. J. Bernstein (2004), How to find smooth parts of integers. https://cr.yp.to/factorization/smoothparts-20040510.pdf
4. D. J. Bernstein (2006), Curve25519: new Diffie-Hellman speed records, PKC 2006, 207-228.
5. N. Heninger, Z. Durumeric, E. Wustrow, J. A. Halderman (2012), Mining Your Ps and Qs, USENIX Security 2012, 205-220. https://factorable.net/paper.html
6. D. Lemire (2013), Fastest way to compute the greatest common divisor. https://lemire.me/blog/2013/12/26/fastest-way-to-compute-the-greatest-common-divisor/
7. T. Pornin (2020), Optimized Binary GCD for Modular Inversion, IACR ePrint 2020/972. https://eprint.iacr.org/2020/972

## Phụ lục: cách chạy lại
- Tuần 1: xem `README.md`.
- Tuần 2, 3: `make test` rồi `make bench` trong từng thư mục. Tuần 2 có thêm `make bench-ctz`.

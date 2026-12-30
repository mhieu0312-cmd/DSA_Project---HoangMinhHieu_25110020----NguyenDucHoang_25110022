# Chuẩn bị vấn đáp

Ôn chéo: người này hỏi phần của người kia, vì Thầy có thể hỏi ai cũng được.

## 1. Kịch bản demo (khoảng 2 đến 3 phút)
Chuẩn bị trước giờ vấn đáp: cắm sạc, tắt game và cuộc gọi, tải sẵn repo để không phụ thuộc mạng.

```bash
git clone https://github.com/mhieu0312-cmd/DSA_Project---HoangMinhHieu_25110020----NguyenDucHoang_25110022 demo
cd demo
```

| Bước | Lệnh | Thời gian | Nói gì |
|---|---|---|---|
| 1. Tuần 1 | `cd Phase2_Week1 && gcc -O2 -o test_gcd test_gcd.c gcd.c inputs.c && ./test_gcd` | 1 giây | Euclid và Binary cho cùng kết quả |
| 2. Tuần 2, test | `cd ../Phase2_Week2 && make test` | 1 giây | Thuật toán Pornin tính đúng |
| 3. Tuần 2, đo | `make gcd_ctz_bench_O3 && ./gcd_ctz_bench_O3 /tmp/demo.csv` | 8 giây | Chỉ vào nhóm 64 random: bản bỏ rẽ nhánh nhanh nhất |
| 4. Tuần 3, test | `cd ../Phase2_Week3 && make test` | 6 giây | Ba cách tìm khóa yếu cho cùng kết quả |
| 5. Tái lập | `sha256sum batch_gcd_verify.csv` | tức thì | Bắt đầu bằng `b5a713c2`, giống mã trong README |

Thời gian đo trên Ubuntu 24.04 (WSL2), máy Hiếu. Không chạy `make bench` của tuần 3 khi demo vì mất khoảng 80 giây, mở sẵn `batch_gcd_scaling.png` để nói thay.

Trên Windows: tên file chạy có thêm `.exe`, và thay `/tmp/demo.csv` bằng `demo.csv`.

## 2. Câu hỏi và gợi ý trả lời

### Tuần 1: lý thuyết
**1. Vì sao gcd(a, b) = gcd(b, a mod b)?**
a mod b = a - q x b. Số nào chia hết cả a và b thì cũng chia hết a - q x b, và ngược lại. Hai cặp có cùng tập ước chung nên cùng GCD.

**2. Vì sao Fibonacci là trường hợp xấu nhất của Euclid?**
Với hai số Fibonacci liên tiếp, phép chia nào cũng có thương bằng 1 (trừ bước cuối), nên số giảm chậm nhất.

**3. Con số 1,44 bước mỗi bit từ đâu ra?**
Fibonacci tăng khoảng 1,618 lần mỗi bước. Muốn tăng gấp 2 (thêm 1 bit) thì cần 1 / log2(1,618) = 1,44 bước.

**4. Binary GCD có độ phức tạp bao nhiêu?**
Với số n bit có O(n) bước, mỗi bước làm bớt ít nhất 1 bit. Mỗi phép trừ hoặc dịch trên số n bit tốn O(n) phép toán bit, nên tổng là O(n^2). Với số 32 hoặc 64 bit thì mỗi phép là một lệnh máy.

**5. Extended GCD dùng để làm gì?**
Tìm x, y sao cho a x + b y = gcd(a, b). Nếu gcd = 1 thì x là nghịch đảo của a theo modulo b. Nhóm dùng nó để tính khóa bí mật d ở tuần 3.

### Tuần 2: tối ưu
**6. `ctz(48)` bằng mấy?**
48 = 110000 trong hệ nhị phân, có 4 số 0 ở cuối, nên bằng 4. Dịch phải 4 bit ra 3.

**7. Vì sao bản dịch từng bit thua Euclid ở số ngẫu nhiên?**
Nó phải dịch khoảng 88 lần mỗi lần gọi (số 64 bit), lần nào cũng kiểm tra điều kiện, mà số ngẫu nhiên thì CPU khó đoán đúng.

**8. Làm sao biết là do đoán sai nhánh?**
Khi chỉ lặp 10 cặp, bản dịch từng bit nhanh lên khoảng 5 lần, còn bản bỏ rẽ nhánh thay đổi ít. Đây là suy ra từ thời gian, nhóm chưa đo trực tiếp số lần đoán sai.

**9. Bỏ rẽ nhánh có phải lúc nào cũng nhanh nhất không?**
Không. Khi lặp 10 cặp hoặc với nhóm Fibonacci, bản `ctz` nhanh hơn, vì CPU đoán đúng được.

**10. Ý tưởng chính của Pornin là gì?**
Làm nhiều bước trên số xấp xỉ 64 bit trước, rồi mới cập nhật số lớn một lần. Nhờ vậy ít phải tính trên số 255 bit.

**11. Tỷ lệ của nhóm là 1,44 và 1,54, bài báo 1,47. Vì sao lệch?**
Bài báo dùng hợp ngữ trên CPU khác, nhóm viết C và không tắt TurboBoost. Vì vậy nhóm so tỷ lệ, không so số chu kỳ.

### Tuần 3: khóa RSA yếu
**12. Vì sao hai khóa chung một số nguyên tố thì nguy hiểm?**
GCD của hai số N ra ngay số chung p. Có p thì có q = N / p, rồi tính được phi và khóa bí mật d.

**13. Dữ liệu có phải thật không?**
Không, là khóa 64 bit nhóm tự sinh. Lỗi trùng số nguyên tố thì có thật (Heninger 2012). Tự sinh thì biết trước đáp án để kiểm tra.

**14. Batch GCD làm thế nào?**
Nhân tất cả khóa lại thành P theo dạng cây. Đi ngược từ gốc xuống để lấy P mod N^2 cho từng khóa. Chia kết quả cho N rồi tính GCD với N.
Ví dụ khóa 77 trong 77, 91, 221, 437: P = 676.715.039, P mod 77^2 = 2695, 2695 / 77 = 35, gcd(77, 35) = 7.

**15. Vì sao phải mod N^2 mà không mod N?**
P chia hết cho N nên P mod N luôn bằng 0, không biết được gì. Mod N^2 rồi chia cho N thì ra phần tích của các khóa còn lại, theo modulo N.

**16. Khóa 91 trong ví dụ trên thì hai cách ra khác nhau, vì sao?**
91 = 7 x 13 bị lộ cả 7 và 13. Tính từng cặp giữ lại số lớn hơn là 13. Batch GCD so với tích của mọi khóa khác nên ra cả 91. Cả hai cách đều báo 91 là khóa yếu. Trong dữ liệu đo, mỗi khóa yếu chỉ chung một số nguyên tố, hoặc trùng hoàn toàn, nên hai cách ra giống hệt.

**17. Vì sao số khóa khôi phục được ít hơn số khóa yếu 2 khóa?**
Có 2 khóa trùng hoàn toàn. GCD ra chính N nên không tách được p và q.

**18. Batch GCD nhanh hơn nhờ đâu, độ phức tạp bao nhiêu?**
Không phải xét từng cặp. Nhóm nhân số lớn bằng Karatsuba nên thời gian tăng theo khoảng n^1,585, gấp đôi số khóa thì chậm khoảng 3 lần. Đo được từ 2,5 đến 3,5 lần. Tính từng cặp thì chậm 4 lần.

**19. Phần nào của Batch GCD tốn thời gian nhất?**
Cây số dư, khoảng 94% ở 32.768 khóa, vì phải chia số rất lớn.

**20. Lỗi khó nhất nhóm gặp là gì?**
Lỗi trong hàm nhân Karatsuba khi độ dài lẻ: phần cao dài hơn phần thấp nên bị mất một mảnh (sửa ở commit `737e839`). Hoàng kể chi tiết phần này.

### Về AI
**21. AI làm phần nào, em làm phần nào?**
Trả lời đúng theo bảng khai báo trong báo cáo. Phần nào AI viết thì nói AI viết, rồi giải thích code đó chạy ra sao.

## 3. Những điều không nên nói quá
- "Đã chứng minh do đoán sai nhánh": chỉ là phù hợp với số đo.
- "Chậm ở 32.768 khóa do tràn cache": nhóm chưa đo cache, và mỗi lượt chỉ đo 1 lần.
- "Phá được RSA": chỉ tìm được khóa bị trùng số nguyên tố, khóa bình thường không bị.
- "Ubuntu nhanh hơn Windows" ở bảng tuần 3: hai cột đo trên hai máy khác nhau.

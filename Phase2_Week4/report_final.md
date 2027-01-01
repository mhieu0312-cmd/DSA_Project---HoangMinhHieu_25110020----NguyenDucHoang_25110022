# Báo cáo cuối kỳ: GCD Algorithms, Euclidean vs. Binary GCD

Môn: Cấu trúc dữ liệu và giải thuật, lớp DASA240179E_01FIE
GVHD: Huỳnh Xuân Phụng
Nhóm: Hoàng Minh Hiếu 25110020, Nguyễn Đức Hoàng 25110022
Repo: https://github.com/mhieu0312-cmd/DSA_Project---HoangMinhHieu_25110020----NguyenDucHoang_25110022

## Tóm tắt
Báo cáo so sánh hai cách tính GCD: Euclid dùng phép chia lấy dư, Binary GCD dùng dịch bit và phép trừ. Nhóm kiểm chứng định lý Lamé, đếm phép toán của từng thuật toán, cài Extended GCD, đo lại một kết quả của Pornin (2020) và dùng GCD để tìm khóa RSA yếu trong tập tới 32.768 khóa. Với số ngẫu nhiên 64 bit, Binary GCD viết đơn giản chậm hơn Euclid khoảng 2,4 lần, nhưng bản dùng `ctz` và bỏ rẽ nhánh lại nhanh hơn Euclid từ 1,8 đến 2 lần. Tỷ lệ FLT / Pornin nhóm đo được là 1,44 đến 1,54, gần với 1,467 của bài báo. Ở 16.384 khóa, Batch GCD nhanh hơn cách tính từng cặp bằng Euclid khoảng 85 đến 89 lần. Mọi chương trình chạy lại được trên Windows và Ubuntu. Hạn chế: khóa RSA chỉ 64 bit và là dữ liệu mô phỏng, nhóm cũng chưa đo trực tiếp số lần CPU đoán sai nhánh.

## 1. Giới thiệu
Ước chung lớn nhất (GCD) của hai số là số lớn nhất mà cả hai cùng chia hết. GCD được dùng để rút gọn phân số, tìm nghịch đảo modulo và trong mật mã, ví dụ như RSA.

Có hai cách tính GCD phổ biến. Euclid dùng phép chia lấy dư, ít bước nhưng mỗi bước tốn thời gian. Binary GCD chỉ dùng dịch bit, so sánh và trừ, nhiều bước hơn nhưng mỗi bước nhẹ. Câu hỏi chính của báo cáo là: **khi nào Binary GCD nhanh hơn Euclid?**

### Kế thừa từ vòng 1
Nhóm làm tiếp đề tài của Trương Ngọc Lâm (25110034) và Huỳnh Đức Gia Lạc (25110033), được phép dùng lại code. Code và báo cáo cũ giữ nguyên trong thư mục `round1_baseline`.

| | Vòng 1 | Vòng 2 (nhóm này) |
|---|---|---|
| Thuật toán | Euclid, Binary GCD, Extended Euclid | Thêm Binary dùng `ctz`, bỏ rẽ nhánh, Pornin, Batch GCD |
| Cỡ số | `int`, dưới 100 nghìn | 32 bit, 64 bit và số lớn |
| Dữ liệu | random, coprime, structured, 10 cặp mỗi nhóm | Thêm Fibonacci, 1000 cặp mỗi nhóm |
| Cách đo | `clock()` | Đồng hồ độ phân giải cao, đo nhiều lần lấy trung vị |

Khi đọc lại code vòng 1, nhóm thấy hai điểm cần sửa:
- `rand() % 90000 + 10001` định sinh số tới 100000, nhưng trên Windows `rand()` chỉ ra tới 32767 nên số lớn nhất sinh ra chỉ là 42768.
- `clock()` trên Windows chỉ chính xác tới 1 ms, trong khi mỗi lần đo chỉ mất vài chục ms.

Ngoài ra vòng 1 sinh cặp số riêng cho từng thuật toán. Nhóm đo lại để hai thuật toán chạy trên cùng các cặp số thì so sánh mới công bằng.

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
**Euclid.** Thay (a, b) bằng (b, a mod b) cho đến khi b = 0.

```
trong khi b khác 0:
    r = a mod b
    a = b
    b = r
trả về a
```

Cách này đúng vì a mod b = a - q x b. Số nào chia hết cả a và b thì cũng chia hết a mod b, và ngược lại, nên hai cặp có cùng GCD.

**Binary GCD (Stein, 1967).** Dựa trên ba tính chất:
- Cả hai số chẵn: gcd(a, b) = 2 x gcd(a/2, b/2).
- Chỉ một số chẵn: chia số đó cho 2 thì GCD không đổi, vì số còn lại lẻ.
- Cả hai số lẻ, b >= a: gcd(a, b) = gcd(a, b - a), và b - a là số chẵn nên lại dịch tiếp được.

```
k = số lần chia được cả a và b cho 2
chia a cho 2 đến khi a lẻ
trong khi b khác 0:
    chia b cho 2 đến khi b lẻ
    nếu a > b thì đổi chỗ a và b
    b = b - a
trả về a x 2^k
```

**Chạy tay gcd(48, 18):**

| Bước | Euclid | Binary |
|---|---|---|
| 1 | 48 mod 18 = 12, còn (18, 12) | cùng chia 2 một lần, k = 1, còn (24, 9) |
| 2 | 18 mod 12 = 6, còn (12, 6) | chia 24 cho 2 ba lần, còn (3, 9) |
| 3 | 12 mod 6 = 0, còn (6, 0) | 9 - 3 = 6, chia 2 còn 3, được (3, 3) |
| 4 | | 3 - 3 = 0, dừng với a = 3 |
| Kết quả | 6 | 3 x 2^1 = 6 |

**Độ phức tạp.** Với số n bit, cả hai đều cần O(n) bước. Khác nhau ở việc làm trong mỗi bước. Với số 32 và 64 bit, thời gian thực tế phụ thuộc vào phép chia tốn bao nhiêu và CPU đoán rẽ nhánh đúng hay sai (mục 3). Mục 2.2 và 2.3 trình bày kỹ hơn.

| Thuật toán | Số bước, xấu nhất | Mỗi bước làm gì |
|---|---|---|
| Euclid | khoảng 1,44 bước mỗi bit | 1 phép chia lấy dư |
| Binary | tỷ lệ với số bit | dịch bit, so sánh, trừ |

### 2.2 Yêu cầu 1: định lý Lamé
Kiểm tra trên Fibonacci 32/64-bit, vét cạn 1 <= b <= a <= 2000 và 100.000 cặp ngẫu nhiên. Tất cả đều nằm trong giới hạn.
- Fibonacci 64-bit lớn nhất: 91 bước.
- Cặp ngẫu nhiên 64-bit nhiều bước nhất: 60 bước.

![Số bước Euclid theo số bit](../Phase2_Week2/lame_steps_vs_bits.png)

> **Self-Explanation** (Nguyễn Đức Hoàng)
>
> Hai số Fibonacci liên tiếp $(F_{k+1}, F_k)$ là trường hợp xấu nhất của thuật toán Euclid vì ở mọi bước chia lấy dư, thương nguyên đều đạt giá trị nhỏ nhất có thể là $q = 1$, khiến số dư giảm chậm nhất ($F_{k+1} \bmod F_k = F_{k-1}$). Nếu dùng phép quy nạp ngược từ trạng thái dừng ($r_m \ge 1 = F_2$, $r_{m-1} \ge 2 = F_3$), bất kỳ cặp nào cần $m$ phép chia đều buộc số nhỏ hơn $b \ge F_{m+1}$.
>
> Hằng số $1{,}44$ xuất phát trực tiếp từ công thức Binet $F_k \approx \varphi^k / \sqrt{5}$ với tỷ lệ vàng $\varphi = (1+\sqrt{5})/2 \approx 1{,}61803$. Lấy logarit hai vế suy ra số bước $m \le \log_\varphi(b) + 1 = \frac{\log_2(b)}{\log_2(\varphi)} + 1 \approx 1{,}4404 \cdot \text{số bit} + 1$. Với hệ cơ số 10, vì $\log_{10}(\varphi) \approx 0{,}20899 > 1/5$ nên mỗi chữ số thập phân của $b$ tốn không quá $5$ phép chia — đó chính là phát biểu của Định lý Lamé.
>
> Dữ liệu chạy từ `lame_verify.c` xác nhận cận này là chặt: với 64-bit, cặp $(F_{93}, F_{92})$ có $b = F_{92}$ dài 63 bit cần đúng 91 bước (khớp sát $\lfloor 1{,}4404 \times 63 \rfloor = 90$ và bằng đúng $\lfloor \log_\varphi(F_{92}) \rfloor + 1 = 91$). Ngược lại, trên 100.000 cặp ngẫu nhiên 64-bit, ca lớn nhất chỉ tốn 60 bước và trung bình khoảng 37 bước, phù hợp với kết quả trung bình lý thuyết $\frac{12\ln 2}{\pi^2}\ln N \approx 0{,}584 \cdot \text{số bit}$ (Knuth, TAOCP Vol. 2, Sec. 4.5.2).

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

> **Self-Explanation** (Nguyễn Đức Hoàng)
>
> Trong Binary GCD, mỗi bước lặp đều loại đi ít nhất một bit 0 ở cuối của $a$ hoặc $b$ (hoặc trừ hai số lẻ thành số chẵn rồi dịch phải 1 bit), nên tổng độ dài bit của $(a, b)$ giảm tối thiểu 1 bit sau mỗi vòng lặp. Do đó thuật toán tốn $O(n)$ bước lặp với $n$ là số bit của đầu vào: trên từ máy cố định 32/64-bit, mỗi phép dịch/trừ là một thao tác đơn nên tổng chi phí là $O(n)$ phép toán từ máy; còn với số nguyên lớn $n$-bit tổng quát, mỗi phép trừ và dịch tốn $O(n)$ phép toán bit nên độ phức tạp mức bit là $O(n^2)$.
>
> Bảng `bit_accounting_summary.csv` cho thấy ở 64-bit `random`, Binary thực hiện 519,5 phép toán sơ cấp (gồm 88,3 lần dịch phải, 44,7 phép trừ, 134,7 phép `&`, 23,8 lần hoán đổi và 227,0 phép so sánh), nhiều gấp ~13,8 lần so với 37,5 phép chia lấy dư của Euclid. Tuy nhiên, trên CPU hiện đại mỗi phép dịch/trừ chỉ có độ trễ khoảng 1 chu kỳ, trong khi lệnh chia phần cứng `DIV` tốn hàng chục chu kỳ và khó pipeline. Vì vậy, Binary GCD bản dịch từng bit bị thua bởi chi phí vòng lặp và rẽ nhánh khó đoán, nhưng lại trở nên có lợi rõ rệt khi: (1) bỏ vòng dịch từng bit bằng lệnh phần cứng `TZCNT`/`ctz` và xóa rẽ nhánh so sánh bằng mặt nạ/lệnh `CMOV` (chứng minh ở mục 3), hoặc (2) chạy trên vi điều khiển không có bộ chia nhanh hay trên số nguyên lớn nhiều trăm bit (nơi phép chia đa từ rất đắt).

### 2.4 Yêu cầu 3: Extended GCD
1034 trường hợp đều đúng, trong đó 1000 trường hợp sinh ngẫu nhiên. Có nghịch đảo modulo và phương trình Diophantine.

> **Self-Explanation** (Nguyễn Đức Hoàng)
>
> Extended Euclid không chỉ tìm $g = \gcd(a, b)$ mà còn truy ngược các thương $q = \lfloor a / b \rfloor$ trong quá trình chia để tìm cặp hệ số Bézout $(x, y) \in \mathbb{Z}^2$ thỏa đồng nhất thức $ax + by = g$. Trường hợp quan trọng nhất trong mật mã học là khi $\gcd(e, \varphi(N)) = 1$: đẳng thức trở thành $ex + \varphi(N)y = 1$, suy ra $ex \equiv 1 \pmod{\varphi(N)}$, nghĩa là $d = x \bmod \varphi(N)$ chính là nghịch đảo modulo $e^{-1} \bmod \varphi(N)$.
>
> Trong `extended_gcd.c`, nhóm cài đặt song song cả bản lặp và bản đệ quy trên kiểu 64-bit có dấu (`int64_t`), rồi kiểm tra trực tiếp đẳng thức $ax + by = g$ bằng kiểu số nguyên 128-bit (`__int128`) để tuyệt đối không bị tràn số khi nhân hai toán hạng 64-bit. Toàn bộ 1.034 ca kiểm thử đều đạt (17 ca mẫu dương/âm/biên/Fibonacci, 8 ca nghịch đảo modulo gồm khóa RSA với $e = 65537$, 9 ca phương trình Diophantine tuyến tính $ax + by = c$, và 1.000 ca ngẫu nhiên 64-bit có dấu).
>
> Chính thuật toán này được nối thẳng sang mục 4: ngay khi Pairwise GCD hoặc Batch GCD tìm được một thừa số nguyên tố $p$ của khóa RSA yếu $N = p \cdot q$, hàm `rsa_recover_and_verify()` tính $q = N/p$, $\varphi(N) = (p - 1)(q - 1)$, gọi Extended GCD để khôi phục khóa bí mật $d = e^{-1} \bmod \varphi(N)$ và xác minh giải mã khép kín $(m^e)^d \equiv m \pmod N$.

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

Nhận xét:
- **random và coprime:** Binary chậm hơn Euclid từ 2,2 đến 4,8 lần trên cả hai hệ điều hành. Ít bước hơn đã giúp Euclid thắng, dù mỗi phép chia tốn thời gian hơn.
- **fibonacci:** Binary nhanh hơn Euclid từ 3,2 đến 4,8 lần. Đây là trường hợp xấu nhất của Euclid nên số phép chia tăng hơn gấp đôi, còn số bước của Binary gần như không đổi (bảng ở mục 2.3).
- **structured:** một số chia hết cho số kia, cả hai chỉ cần vài bước nên chênh lệch chỉ khoảng 2 ns trở xuống.

Lưu ý với nhóm fibonacci: chỉ có 10 cặp khác nhau nên CPU dễ nhớ được đường rẽ nhánh, làm Binary trông nhanh hơn. Mục 3.2 kiểm tra điều này.

Như vậy, Binary GCD viết đơn giản không nhanh hơn Euclid với dữ liệu thông thường. Chương 3 tìm cách cải thiện.

## 3. Tối ưu và so với bài báo
![Tóm tắt kết quả tuần 2](week2_summary.png)

### 3.1 Các phiên bản Binary GCD
Số ngẫu nhiên 64-bit, trung vị, ns, máy Hiếu.

| Phiên bản | Windows `-O0` | Windows `-O2` | Windows `-O3` | Ubuntu `-O3` |
|---|---|---|---|---|
| Euclid | 249 | 150 | 148 | 139 |
| Binary dịch từng bit | 619 | 378 | 363 | 335 |
| Binary dùng `ctz` | 329 | 158 | 155 | 149 |
| Binary `ctz` (hàm của Hiếu) | 283 | 161 | 158 | 145 |
| Binary bỏ rẽ nhánh | 145 | 77 | 76 | 78 |

**Bản dịch từng bit.** Khi b chẵn, chương trình dịch phải 1 bit rồi kiểm tra lại, cứ thế đến khi b lẻ. Với hai số ngẫu nhiên 64 bit, mỗi lần gọi phải dịch khoảng 88 lần (mục 2.3), và sau mỗi lần dịch lại phải kiểm tra điều kiện.

**Bản dùng `ctz`.** `ctz` đếm số bit 0 ở cuối của một số. Ví dụ 48 viết ở hệ nhị phân là 110000, có 4 số 0 ở cuối, nên dịch một lần 4 bit là ra 3. Vòng lặp dịch từng bit được thay bằng một lần dịch, nên thời gian giảm hơn một nửa, gần bằng Euclid.

**Bản bỏ rẽ nhánh.** Bản dùng `ctz` vẫn còn lệnh `if (a > b)` để đổi chỗ hai số. Với số ngẫu nhiên, CPU khó đoán được điều kiện này đúng hay sai, mà mỗi lần đoán sai thì phải làm lại nên tốn thời gian. Bản bỏ rẽ nhánh tính hiệu d = b - a, rồi dùng phép toán bit để lấy số nhỏ hơn và giá trị tuyệt đối của d mà không cần `if`. Ví dụ a = 5, b = 3 thì sau bước này a = 3, còn hiệu là 2, dịch tiếp thành 1.

Kết quả với `-O3` trên Windows: bản bỏ rẽ nhánh nhanh gấp 1,96 lần Euclid và gấp 4,8 lần bản dịch từng bit. Hàm `ctz` do Hiếu viết có tốc độ ngang bản `ctz` mẫu.

Mức tối ưu của trình biên dịch cũng ảnh hưởng nhiều: từ `-O0` lên `-O2` thời gian giảm khoảng 40 đến 50%, còn từ `-O2` lên `-O3` gần như không đổi.

> **Self-Explanation** (Hoàng Minh Hiếu)
>
> Thứ nhất là phép chia. Euclid mỗi bước phải tính a % b. Phép chia nguyên trên CPU chậm, khoảng 20–40 chu kỳ, và khó chạy song song. Bản nhị phân chỉ dùng trừ, dịch bit và so sánh, mỗi phép khoảng 1 chu kỳ. Nó cần nhiều bước hơn, nhưng mỗi bước rẻ hơn Euclid hàng chục lần.
>
> Thứ hai là ctz (count trailing zeros). Bản nhị phân gốc dịch phải từng bit trong vòng lặp để bỏ các thừa số 2. ctz là một lệnh phần cứng (tzcnt/bsf) làm việc đó trong một lần. Nó thay cả vòng lặp con có nhiều rẽ nhánh bằng một lệnh.
>
> Thứ ba là rẽ nhánh. Câu if (a > b) gần như ngẫu nhiên, nên bộ dự đoán nhánh đoán sai khoảng 50%. Mỗi lần sai, pipeline bị xả và mất khoảng 15–20 chu kỳ. Bản bỏ rẽ nhánh dùng min/max hoặc cmov nên không có nhánh để đoán sai. Nó tính thêm vài phép, nhưng pipeline luôn đầy.
>
> Kết luận: thêm vài phép rẻ thì đáng, vì ta tránh được phép chia đắt và tránh được các lần đoán sai nhánh.

### 3.2 Phép thử cặp lặp lại
Mục 3.1 cho rằng bản cũ chậm vì CPU đoán sai nhánh. Để kiểm tra, nhóm sinh 1000 cặp số ngẫu nhiên 64 bit rồi đo theo hai cách:
- Chạy lần lượt cả 1000 cặp, lặp lại nhiều lần.
- Lấy 20 nhóm, mỗi nhóm 10 cặp trong số đó, lặp lại nhiều lần trong từng nhóm rồi lấy trung bình 20 nhóm.

Các cặp đều là số ngẫu nhiên 64 bit nên số phép toán trung bình gần như nhau, và số lần gọi mỗi lượt đo cũng bằng nhau. Khác nhau ở chỗ khi chỉ lặp 10 cặp, CPU có thể nhớ được thứ tự rẽ nhánh và đoán đúng nhiều hơn.

Thời gian trung bình mỗi lần gọi (ns):

| Phiên bản | Windows, 1000 cặp | Windows, 10 cặp | Ubuntu, 1000 cặp | Ubuntu, 10 cặp |
|---|---|---|---|---|
| Euclid | 154,4 | 103,1 | 137,8 | 93,2 |
| Binary dịch từng bit | 368,5 | 74,3 | 339,0 | 70,6 |
| Binary dùng `ctz` | 158,3 | 40,0 | 148,3 | 36,0 |
| Binary `ctz` (hàm của Hiếu) | 165,2 | 41,0 | 140,7 | 37,0 |
| Binary bỏ rẽ nhánh | 78,5 | 67,4 | 79,0 | 78,3 |

Khi chỉ lặp 10 cặp, bản dịch từng bit nhanh lên khoảng 5 lần và bản `ctz` nhanh lên khoảng 4 lần. Bản bỏ rẽ nhánh thay đổi ít: giảm 14% trên Windows và gần như giữ nguyên trên Ubuntu. Kết quả này phù hợp với nhận định rằng đoán sai nhánh là nguyên nhân chính làm bản cũ chậm.

Từ đây có hai điều cần chú ý:
- Bản `ctz` khi lặp 10 cặp còn nhanh hơn bản bỏ rẽ nhánh. Vậy bỏ rẽ nhánh chỉ có lợi khi dữ liệu khó đoán, như số ngẫu nhiên.
- Khi đo thời gian phải dùng đủ nhiều cặp khác nhau. Nếu lặp quá ít cặp thì bản có rẽ nhánh sẽ trông nhanh hơn thực tế.

Hạn chế: nhóm suy ra điều này từ thời gian chạy, chưa đo trực tiếp số lần CPU đoán sai nhánh.

> **Self-Explanation** (Hoàng Minh Hiếu)
>
> Ở mục 3.1 nhóm đoán bản cũ chậm vì CPU hay đoán sai hướng rẽ nhánh. Đó mới chỉ là giả thuyết. Phép thử này giữ nguyên thuật toán và chỉ đổi dữ liệu đầu vào cho CPU dễ đoán hơn. Nếu thời gian giảm mạnh thì giả thuyết được ủng hộ.
>
> CPU có bộ dự đoán nhánh ghi nhớ kết quả các lần rẽ nhánh trước đó. Với 10 cặp lặp đi lặp lại, chuỗi kết quả của lệnh `if` cũng lặp lại, nên CPU học được quy luật và đoán đúng. Với 1000 cặp khác nhau, chuỗi này quá dài để nhớ, nên CPU đoán gần như ngẫu nhiên và sai nhiều.
>
> Hai cách đo dùng cùng loại dữ liệu (số ngẫu nhiên 64 bit), nên số phép toán trung bình mỗi cặp gần như bằng nhau, và số lần gọi hàm mỗi lượt cũng bằng nhau. Khác biệt chính là số cặp khác nhau (1000 hay 10), tức mức độ khó đoán của nhánh. Vì vậy chênh lệch thời gian chủ yếu đến từ việc đoán nhánh.
>
> Kết quả trên Windows: bản dịch từng bit giảm từ 368 xuống 74 ns (nhanh hơn khoảng 5 lần), bản `ctz` từ 158 xuống 40 ns (khoảng 4 lần), còn bản bỏ rẽ nhánh chỉ từ 78 xuống 67 ns (khoảng 14%). Trên Ubuntu xu hướng giống hệt. Hai bản có nhiều rẽ nhánh được lợi nhiều nhất khi CPU đoán đúng, điều đó ủng hộ kết luận rằng đoán sai nhánh là nguyên nhân chính làm chúng chậm.
>
> Bản bỏ rẽ nhánh không có lệnh `if` để đổi chỗ hai số, nên dữ liệu dễ hay khó đoán gần như không ảnh hưởng; trên Ubuntu nó gần như giữ nguyên (79 xuống 78 ns). Phần giảm nhỏ còn lại có thể do vòng lặp `while` vẫn còn một nhánh thoát vòng lặp mà CPU phải đoán.
>
> Bài học khi đo thời gian là phải dùng đủ nhiều cặp dữ liệu khác nhau. Nhóm Fibonacci ở tuần 1 chỉ có tối đa 10 cặp khác nhau, nên bản có rẽ nhánh trông nhanh hơn thực tế. Kết quả này cũng cho thấy bỏ rẽ nhánh chỉ có lợi khi dữ liệu khó đoán: khi lặp 10 cặp, bản `ctz` (40 ns) còn nhanh hơn bản bỏ rẽ nhánh (67 ns).
>
> Hạn chế: nhóm suy ra nguyên nhân từ thời gian chạy và chưa đo trực tiếp số lần đoán sai nhánh, nên kết luận mới ở mức hợp lý, chưa chắc chắn. Muốn chắc hơn thì dùng bộ đếm phần cứng, ví dụ `perf stat -e branch-misses` trên Linux, rồi so số lần đoán sai giữa hai cách chạy.

### 3.3 Yêu cầu 4: đo lại kết quả của Pornin (2020)
Nghịch đảo modulo 2^255 - 19, 100 phép nối tiếp, 2000 lượt, bỏ 1000 lượt đầu.

| Nguồn | FLT / Pornin |
|---|---|
| Bài báo | 1,467 |
| Máy Hoàng, Windows | 1,44 |
| Máy Hiếu, Windows | 1,54 |
| Máy Hiếu, Ubuntu | 1,54 |

Khác bài báo: nhóm viết C thường, bài báo dùng hợp ngữ; nhóm không tắt TurboBoost.

> **Self-Explanation** (Nguyễn Đức Hoàng)
>
> Với số 255-bit ($p = 2^{255} - 19$), Binary GCD cổ điển (Algorithm 1) phải lặp cố định 509 bước trên toàn bộ 4 limb 64-bit, khiến chi phí truy cập và cộng/trừ số lớn lặp lại quá nhiều. Ý tưởng lõi của Pornin (2020) là ở mỗi vòng ngoài, chỉ trích ra hai giá trị xấp xỉ 62-bit gồm 31 bit cao nhất và 31 bit thấp nhất của $(a, b)$, rồi chạy liên tiếp $k - 1 = 30$ bước Binary GCD cục bộ hoàn toàn trong thanh ghi 64-bit (đúng bản đã hiệu đính của Tim Taubert) để tích lũy ma trận hệ số cập nhật $2 \times 2$ $(f_0, g_0, f_1, g_1)$ nén gọn bằng độ lệch $2^{31} - 1$. Chỉ sau 30 bước đó, thuật toán mới cập nhật lại $(a, b)$ và $(u, v)$ kích thước 255-bit đúng một lần, nhờ vậy giảm số lần thao tác số lớn gần 30 lần (17 vòng ngoài thay vì 509 bước) trong khi vẫn giữ luồng thực thi hằng số thời gian (constant-time).
>
> Khi đo đối chiếu với Fermat's Little Theorem ($y^{p-2} \bmod p$, 254 phép bình phương + 11 phép nhân), việc viết thêm bản FLT biểu diễn `5x51` (5 limb 51-bit, dư 13 bit mỗi limb để trì hoãn nhớ `carry` sau mỗi phép nhân) là bắt buộc để so công bằng. Bài báo gốc so `pornin_opt` với bản FLT tối ưu trên trường $\mathbb{F}_{2^{255}-19}$; nếu nhóm chỉ so với FLT biểu diễn `4x64` đơn giản (bị nghẽn chuỗi nhớ liên tiếp), tỷ số nhảy vọt lên `2,74x–2,92x`, tạo ảo giác nhanh vượt xa bài báo. Khi đặt ngang hàng với `flt_5x51`, kết quả của nhóm là `1,44x` (Windows Hoàng) và `1,54x` (Windows/Ubuntu Hiếu), chỉ lệch khoảng 2–5% so với `1,467x` của Pornin (2020) — mức sai lệch hoàn toàn hợp lý do nhóm viết bằng C11 thuần (không dùng hợp ngữ BMI2/ADX), dùng trình biên dịch khác và không tắt TurboBoost.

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

Kết quả ghi lại cho 4 khóa là 7, 13, 13, 0. Số 0 nghĩa là khóa an toàn. Khóa 91 bị lộ cả 7 và 13, chương trình giữ số lớn hơn. (Batch GCD ở mục 4.3 so với tích của mọi khóa khác nên với khóa này ra cả 91; hai cách đều báo đây là khóa yếu.) Giữ số lớn hơn còn giúp nhận ra khóa trùng: khi hai khóa giống hệt nhau, GCD bằng chính khóa đó nên luôn lớn hơn mọi thừa số.

Với n khóa thì có n(n-1)/2 cặp, nên số lần gọi GCD là O(n^2). Với 16.384 khóa là 134.209.536 cặp. Số khóa tăng gấp đôi thì thời gian tăng khoảng 4 lần: từ 8.192 lên 16.384 khóa, bản Euclid tăng từ 7,6 giây lên 30,4 giây (máy Hoàng).

Nhóm chạy cách này với hai hàm GCD: Euclid của tuần 1 và bản bỏ rẽ nhánh của tuần 2. Bản bỏ rẽ nhánh nhanh hơn khoảng 2,3 lần, nhưng số cặp vẫn giữ nguyên nên thời gian vẫn tăng theo n^2. Muốn nhanh hơn nhiều thì phải đổi thuật toán, đó là Batch GCD ở mục 4.3.

### 4.3 Cách 2: Batch GCD
Thuật toán Batch GCD của Bernstein (2004) — được Heninger và cộng sự (2012) dùng để quét hàng triệu khóa RSA trên Internet — thay vì tính $\binom{n}{2}$ cặp rời rạc, gom tất cả $n$ khóa vào một cây nhị phân để tính đồng loạt $\gcd(N_i, \prod_{j \ne i} N_j)$ qua 3 pha:

1. **Product Tree (Cây tích, đi từ lá lên gốc):** Tầng lá là các khóa $P_{0,i} = N_i$. Mỗi nút cha ở tầng trên là tích hai nút con kề nhau (nếu số nút ở một tầng là lẻ thì đẩy thẳng nút cuối lên tầng trên), dừng ở gốc $P = \prod_{i=0}^{n-1} N_i$.
2. **Remainder Tree (Cây số dư, đi từ gốc xuống lá):** Bắt đầu tại gốc với $R_{\text{root}} = P$. Khi đi xuống mỗi nút con $v$, tính $R_v = R_{\text{parent}} \bmod P_v^2$. Bằng quy nạp theo chiều sâu cây, tại mỗi lá $i$ ta thu được đúng $R_{0,i} = P \bmod N_i^2$.
3. **Leaf GCD (Trích thừa số tại lá):** Vì $N_i \mid P$, nên $R_{0,i}$ chia hết cho $N_i$, và thương nguyên $z_i = R_{0,i} / N_i$ thỏa $z_i \equiv \prod_{j \ne i} N_j \pmod{N_i}$. Cuối cùng tính $g_i = \gcd(z_i, N_i)$ bằng Binary GCD 64-bit (`__builtin_ctzll`, quy ước $\gcd(0, N_i) = N_i$). Nếu $g_i > 1$, khóa $N_i$ dùng chung thừa số với ít nhất một khóa khác.

**Ví dụ tính tay trên đúng 4 khóa của mục 4.2** ($N_0 = 77 = 7 \times 11$, $N_1 = 91 = 7 \times 13$, $N_2 = 221 = 13 \times 17$, $N_3 = 437 = 19 \times 23$):

- *Pha 1 – Cây tích:*
  - Tầng 1: $P_{1,0} = 77 \times 91 = 7.007$; $P_{1,1} = 221 \times 437 = 96.577$.
  - Gốc: $P = 7.007 \times 96.577 = 676.715.039$.
- *Pha 2 – Cây số dư:*
  - Tầng 1: $R_{1,0} = 676.715.039 \bmod 7.007^2 = 38.440.402$; $R_{1,1} = 676.715.039 \bmod 96.577^2 = 676.715.039$ (vì $P < 96.577^2$).
  - Tầng lá:
    - $N_0 = 77$: $R_{0,0} = 38.440.402 \bmod 77^2 = 2.695 \Rightarrow z_0 = 2.695 / 77 = 35 \Rightarrow \gcd(35, 77) = \mathbf{7}$ (lộ thừa số $7$).
    - $N_1 = 91$: $R_{0,1} = 38.440.402 \bmod 91^2 = 0 \Rightarrow z_1 = 0 \Rightarrow \gcd(0, 91) = \mathbf{91}$ (phát hiện yếu; kết quả ra chính $N_1$ vì $91 = 7 \times 13$ dùng chung **cả hai** thừa số với hai khóa khác là $77$ và $221$, khiến $91^2 \mid P$ nên $R_{0,1} = 0$ — đây là trường hợp đặc trưng của Batch GCD cần bước quét phụ trên tập khóa yếu vừa lọc để tách riêng $7$ và $13$).
    - $N_2 = 221$: $R_{0,2} = 676.715.039 \bmod 221^2 = 22.984 \Rightarrow z_2 = 22.984 / 221 = 104 \Rightarrow \gcd(104, 221) = \mathbf{13}$ (lộ thừa số $13$).
    - $N_3 = 437$: $R_{0,3} = 676.715.039 \bmod 437^2 = 111.872 \Rightarrow z_3 = 111.872 / 437 = 256 \Rightarrow \gcd(256, 437) = \mathbf{1}$ (an toàn).

**Cài đặt thư viện số nguyên lớn thuần C11 (`bigint.h`, `bigint.c`):** Do không dùng thư viện ngoài như GMP, nhóm tự cài số nguyên không dấu độ dài tùy ý cơ số $2^{64}$ (`uint64_t` little-endian): nhân schoolbook cho số nhỏ (`< 32` limbs) và **Karatsuba** $O(n^{1{,}585})$ cho số lớn kèm bình phương tối ưu `bi_sqr`; chia lấy dư kết hợp fast-path 1 limb, **Knuth Algorithm D** (`< 64` limbs) và chia nhanh đệ quy **Newton-Raphson / Barrett** (`>= 64` limbs). Trong quá trình phát triển ở $N = 2.048$, nhóm gặp lỗi treo vòng lặp hiệu chỉnh phép chia do hàm nhân Karatsuba bị rơi limb cao nhất khi hai toán hạng có độ dài bằng nhau và lẻ (`b0n < b1n` truyền sai thứ tự vào `u64_add`). Lỗi này đã được sửa triệt để tại commit `737e839`, đồng thời bổ sung giới hạn an toàn cho vòng điều chỉnh Barrett và kiểm thử chia chéo với Knuth D lên tới kích thước 16.384/8.192 limbs.

### 4.4 Kiểm chứng
- Ba cách cho cùng kết quả (`batch_gcd_verify.csv`).
- Từ thừa số tìm được tính lại d rồi thử (m^e)^d = m (mod N).
- Khóa trùng hoàn toàn thì không khôi phục được, vì GCD ra chính N.
- Cả ba bộ kiểm thử tự động đều đạt 100% (0 lỗi, 0 cảnh báo): `bigint_selftest` (100% PASS, gồm 600 phép nhân Karatsuba vs. schoolbook, 600 phép chia Newton vs. Knuth D và chia quy mô 2049/1024, 5001/2500, 16384/8192 limbs), `rsa_pairwise_test` (727/727 PASS), và `batch_gcd_test` (26/26 PASS, gồm 10 ca biên $n = 0, 1, 2, 3, 5, 7$ và đối chiếu chéo `N = 64..2048`).
- File kiểm chứng tất định `Phase2_Week3/batch_gcd_verify.csv` (mở chế độ nhị phân `"wb"`, thuần LF, 0 ký tự CR) tái lập trùng khớp từng byte trên Windows và Ubuntu Linux với mã SHA-256: `b5a713c2f88308ea585afd876309fa262e75f22478f2a454bdaf7d761c725290`.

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

> **Self-Explanation** (Nguyễn Đức Hoàng; Hiếu đọc lại và chốt chung)
>
> Batch GCD tăng chậm hơn hẳn vì thay vì so từng cặp $O(N^2)$, thuật toán chỉ nhân và chia trên $\log_2 N$ tầng cây nhị phân với tổng độ dài bit mỗi tầng là $O(N)$. Nếu dùng phép nhân FFT $O(n \log n)$, độ phức tạp tổng đạt $O(N \log^2 N)$; trong cài đặt thuần C11 dùng Karatsuba $O(n^{1{,}585})$, khi tăng gấp đôi số khóa $N$, thời gian tăng theo hệ số xấp xỉ $2^{1{,}585} \approx 3{,}00$ — khớp sát số đo thực tế `2,84x–2,91x` từ 4.096 → 16.384 trên máy Hoàng (hồi quy log-log cho độ dốc $\sim N^{1{,}53}$). Riêng bước từ $16.384 \to 32.768$, tỷ lệ nhích lên `3,50x`, có thể do vượt cache L2/L3.
>
> Trong 3 pha của Batch GCD, Remainder Tree chiếm ~94% tổng thời gian (ở $N = 32.768$: `1.130,5 ms / 1.202,1 ms`) vì mỗi nút con phải bình phương $P_c^2$ rồi chia lấy dư số lớn, còn Product Tree chỉ tốn ~5–6% và bước GCD tại lá tốn dưới 1%. Kết quả này minh họa trực tiếp bài học cốt lõi về thiết kế giải thuật: tối ưu mức vi kiến trúc cho từng lần gọi GCD (bỏ rẽ nhánh) chỉ giảm được hệ số hằng khoảng `2,3x` nhưng không thay đổi đường cong $O(N^2)$, trong khi đổi sang thuật toán Batch GCD cho lợi ích tăng theo quy mô $N$ — đạt **88,6x** so với Euclid (và **38,1x** so với bản bỏ rẽ nhánh) tại 16.384 khóa, đồng thời mở rộng mượt tới 32.768 khóa chỉ trong 1,20 giây.

## 5. Chạy lại trên nhiều máy
| | Máy Hiếu, Windows | Máy Hiếu, Ubuntu | Máy Hoàng, Windows |
|---|---|---|---|
| CPU | i5-13450HX | i5-13450HX | i9-12900H |
| Hệ điều hành | Windows 11 Home | Ubuntu 24.04.5 trong WSL2 | Windows |
| gcc | 16.2.0 | 13.3.0 | 16.1.0 |

- Ubuntu đo lặp lại, lúc đo có vài ứng dụng chạy nền. Các lượt của tuần 3 lệch nhau tối đa 4,3%.
- Bộ test cả 3 tuần đều qua trên Ubuntu.

## 6. Kết luận
**Trả lời câu hỏi chính.** Binary GCD chỉ nhanh hơn Euclid trong hai trường hợp:
- Dữ liệu là trường hợp xấu nhất của Euclid, như cặp Fibonacci.
- Viết bằng `ctz` và bỏ rẽ nhánh. Khi đó Binary nhanh hơn Euclid từ 1,8 đến 2 lần ở số ngẫu nhiên 64 bit.

Bản viết đơn giản thì thua Euclid ở số ngẫu nhiên, dù mỗi bước nhẹ hơn. Ngược lại, bản bỏ rẽ nhánh vẫn làm nhiều phép toán hơn Euclid mà lại nhanh hơn. Vậy chỉ đếm số phép toán là chưa đủ: cách CPU chạy các phép toán đó, nhất là việc đoán rẽ nhánh, cũng ảnh hưởng nhiều.

**Với dữ liệu lớn, đổi thuật toán có lợi hơn tối ưu từng lần gọi.** Ở 16.384 khóa, thay Euclid bằng bản bỏ rẽ nhánh chỉ nhanh hơn khoảng 2,1 đến 2,3 lần, vì số cặp vẫn tăng theo n². Đổi sang Batch GCD thì nhanh hơn 88,6 lần trên máy Hoàng và 85,1 lần trên máy Hiếu.

**Hạn chế:**
- Nguyên nhân đoán sai nhánh được suy ra từ thời gian chạy, chưa đo trực tiếp.
- Khóa RSA chỉ 64 bit và do nhóm tự sinh. Khóa thật dài từ 2048 bit.
- Từ 10.000 khóa trở lên, mỗi điểm chỉ đo 1 lần.
- Lúc đo trên Ubuntu có vài ứng dụng chạy nền. Số đo tuần 3 trên Windows và Ubuntu lấy từ hai máy khác nhau.

**Nếu có thêm thời gian:**
- Đo số lần đoán sai nhánh bằng bộ đếm phần cứng của CPU, ví dụ `perf` trên Linux cài thẳng trên máy.
- Thử Batch GCD với khóa dài hơn, ví dụ 1024 bit, và so phép nhân Karatsuba của nhóm với thư viện GMP.
- Đo lại 32.768 khóa nhiều lần để biết mức chậm thêm ở điểm này là do cache hay do sai số.

## 7. Phân công và giờ công
Chi tiết trong `WORK_LOG.md`. Tuần 1 đến 3 không ghi giờ công nên chỉ có mốc commit.

| Người | Việc chính | Giờ tuần 4 |
|---|---|---|
| Hoàng Minh Hiếu | Tuần 1: `gcd.c`, `inputs.c`, `test_gcd.c`, `bench.c`, `rand_range.c`. Tuần 2: `gcd_ctz_bench.c`, `pornin_bench.c`, `plot_lame.py`, phần `bench-ctz` của `Makefile`. Tuần 3: `rsa_dataset.h/c`, `pairwise_gcd.h/c`, `rsa_pairwise_test.c`, `plot_batch_gcd.py`, `REPORT_OUTLINE.md`, số đo Ubuntu. Tuần 4: mục 1, 2.1, 2.5, 3.1, 3.2, 4.1, 4.2 của báo cáo, `plot_week2_summary.py`, `DEFENSE_GUIDE.md`. | 28,96 |
| Nguyễn Đức Hoàng | Tuần 1: `lame_verify.c`, `bit_accounting.c`, `extended_gcd.c`. Tuần 2: `timer_portable.h`, `pornin_25519.h/c`, `pornin_test.c`, hoàn thiện `pornin_bench.c`/`Makefile`/`README_week2.md`. Tuần 3: `bigint.h/c`, `batch_gcd.h/c`, `batch_gcd_test.c`, `batch_gcd_bench.c`, `Makefile`, `README_week3.md`. Tuần 4: `README.md` gốc, các phần Self-Explanation YC 1–4, mục 4.3/4.4/4.5 của báo cáo; rà soát tổng thể báo cáo, đồng bộ `WORK_LOG.md`, xuất `report_final.pdf`. | 28,78 |

## 8. Khai báo sử dụng AI
Công cụ: Claude Code (Hiếu), Gemini / Google Antigravity (Hoàng). Bảng theo từng file nằm trong README tuần 2 và tuần 3.

| Phần | AI hỗ trợ gì | Nhóm làm gì | Kiểm tra bằng cách nào |
|---|---|---|---|
| Tuần 1 | Hoàng (Antigravity): gợi ý khung 3 module `lame_verify.c`, `bit_accounting.c`, `extended_gcd.c` và bảng CSV. Hiếu (Claude Code): viết `gcd.c`, `inputs.c`, `test_gcd.c`, `bench.c`, `rand_range.c`. | Hoàng: tái sử dụng `gcd.h`/`inputs.h`, chọn 3 cận Lamé, kiểm chứng Bézout bằng `__int128`, RSA $e=65537$ và 1.000 stress test. Hiếu: tạo repo, sắp xếp code vòng 1, đưa code lên và duyệt kết quả. | Biên dịch `gcc -O2 -Wall` (0 cảnh báo); `test_gcd`, 2.001.000 cặp vét cạn Lamé, 8.000/8.000 khớp bit-accounting, 1.034/1.034 PASS Extended GCD. |
| Tuần 2 | Hoàng (Antigravity): khung `timer_portable.h`, số học 4-limb `pornin_25519.c`, `pornin_test.c`, header metadata `pornin_bench.c`, `README_week2.md`. Hiếu (Claude Code): bản mẫu `ctz`/`branchless`, `--repeat`, `pornin_bench.c` (`flt_5x51`), `plot_lame.py`, `bench-ctz`. | Hoàng: sửa lỗi tràn carry 64-bit trong `fe25519_sqr`, kiểm chứng bản sửa lỗi Tim Taubert ($k-1=30$) & độ lệch $(2^{31}-1)$, thêm `fe25519_reduce` cho `flt_5x51`, hợp nhất `Makefile`, đo trên i9-12900H. Hiếu: viết `gcd_stein_ctz`, chọn bản `branchless`, đo `-O0/-O2/-O3` và `pornin_bench` trên máy Hiếu. | `make test` (0 vi phạm Phụ lục A trên 10.000 mẫu 255-bit & 12.034 mẫu 64-bit), đối chiếu 200.289 cặp GCD, xác nhận tỷ lệ `FLT(5x51)/Pornin` 1,44x–1,54x khớp bài báo 1,467x. |
| Tuần 3, phần Hoàng | Antigravity: gợi ý khung `bigint.h/c` (Karatsuba, Knuth D, Newton-Barrett), `batch_gcd.h/c`, `batch_gcd_test.c`, `batch_gcd_bench.c`, `Makefile`, `README_week3.md`. | Chẩn đoán và sửa lỗi rơi limb cao khi độ dài lẻ trong Karatsuba (`b0n < b1n`, commit `737e839`), thêm giới hạn an toàn Barrett, kiểm tra khớp quy ước `factors_out[]` với Hiếu, chạy đo quy mô tới `N = 32.768`. | `make -C Phase2_Week3 all test bench` (0 cảnh báo); `bigint_selftest` 100% PASS tới 16384/8192 limbs; `batch_gcd_test` 26/26 PASS; SHA-256 `batch_gcd_verify.csv` khớp trên Windows/Ubuntu. |
| Tuần 3, phần Hiếu | Claude Code: viết `rsa_dataset.h/c`, `pairwise_gcd.h/c`, `rsa_pairwise_test.c`, `plot_batch_gcd.py`, nháp `REPORT_OUTLINE.md`. | Thống nhất header và cách chia việc với Hoàng, duyệt trước khi push. | `rsa_pairwise_test` 727/727 trên Windows và Ubuntu; kết quả khớp với Batch GCD của Hoàng. |
| Đo trên Ubuntu | Claude Code: hướng dẫn cài Ubuntu trong WSL2, góp ý cách build, hỗ trợ chạy thử | Hiếu: tự build và chạy đối chiếu tái lập cả 3 tuần trên Ubuntu 24.04 WSL2, duyệt kết quả | Đo lặp lại, so các lượt đo |
| Báo cáo này | Claude Code (Hiếu): tạo khung, điền số từ CSV, viết nháp mục 1, 2.1, 2.5, 3.1, 3.2, 4.1, 4.2, vẽ biểu đồ tuần 2, soạn `DEFENSE_GUIDE.md`, nháp Tóm tắt và Kết luận. Antigravity (Hoàng): rà soát bố cục, đối chiếu số liệu CSV và soạn nháp các mục của Hoàng (`README.md`, Self-Explanation 2.2–2.4, 3.3, 4.3, 4.5). | Hoàng: tự kiểm chứng phép tính tay 4 khóa Batch GCD, rà SHA-256, đối chiếu số liệu thực tế và biên tập văn phong. Hiếu: chọn câu hỏi chính của báo cáo (khi nào Binary GCD nhanh hơn Euclid); đọc lại và sửa các mục nháp 1, 2.1, 2.5, 3.1, 3.2, 4.1, 4.2, bỏ các câu nhóm chưa chứng minh được; tự chạy tay ví dụ gcd(48, 18) và ví dụ 77, 91; ghép phần của Hoàng, thống nhất số liệu hai nửa báo cáo. | Đối chiếu từng con số với CSV gốc trên đĩa và kiểm tra lại phép tính tay; Hiếu: đối chiếu số trong bảng với CSV gốc (sai thì sửa báo cáo, không sửa CSV); chạy lại bộ test cả 3 tuần trên Windows và Ubuntu, đo Ubuntu lặp lại (tuần 3 lệch tối đa 4,3%); tính lại bằng tay ví dụ 4 khóa, khóa 77 với d = 43 và ví dụ bỏ rẽ nhánh a = 5, b = 3; ghi rõ hạn chế vào báo cáo. |

## 9. Tài liệu tham khảo
1. G. Lamé (1844), Note sur la limite du nombre des divisions dans la recherche du plus grand commun diviseur entre deux nombres entiers, Comptes Rendus 19, 867-870.
2. J. Stein (1967), Computational problems associated with Racah algebra, Journal of Computational Physics 1(3), 397-405.
3. D. E. Knuth (1997), The Art of Computer Programming, Volume 2: Seminumerical Algorithms, 3rd ed., Section 4.5.2: The Greatest Common Divisor, Addison-Wesley.
4. D. J. Bernstein (2004), How to find smooth parts of integers. https://cr.yp.to/factorization/smoothparts-20040510.pdf
5. D. J. Bernstein (2006), Curve25519: new Diffie-Hellman speed records, PKC 2006, 207-228.
6. N. Heninger, Z. Durumeric, E. Wustrow, J. A. Halderman (2012), Mining Your Ps and Qs, USENIX Security 2012, 205-220. https://factorable.net/paper.html
7. D. Lemire (2013), Fastest way to compute the greatest common divisor. https://lemire.me/blog/2013/12/26/fastest-way-to-compute-the-greatest-common-divisor/
8. T. Pornin (2020), Optimized Binary GCD for Modular Inversion, IACR ePrint 2020/972. https://eprint.iacr.org/2020/972

## Phụ lục: cách chạy lại
- Tuần 1: xem `README.md`.
- Tuần 2, 3: `make test` rồi `make bench` trong từng thư mục. Tuần 2 có thêm `make bench-ctz`.

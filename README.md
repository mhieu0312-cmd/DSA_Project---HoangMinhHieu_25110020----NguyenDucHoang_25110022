# DSA Project - GCD (Euclid vs Binary GCD)

Nhom: Hoang Minh Hieu 25110020, Nguyen Duc Hoang 25110022

Vong 1 la cua nhom Truong Ngoc Lam 25110034 va Huynh Duc Gia Lac 25110033
repo goc: https://github.com/lamtn2910/DSA-Project---TruongNgocLam-25110034---HuynhDucGiaLac-25110033-
nhom minh lam tiep tu code vong 1 (code vong 1 de trong folder round1_baseline, giu nguyen)

## Phase2_Week1 (vong 2 - tuan 1)
- gcd.c : euclid va binary gcd (32 bit va 64 bit)
- inputs.c : tao input (random, coprime, structured, fibonacci)
- test_gcd.c : test
- rand_range.c : kiem tra rand() cua code vong 1
- bench.c : do thoi gian euclid va binary (32/64 bit, 4 loai input)

chay test (dung trong folder Phase2_Week1):
cd Phase2_Week1
gcc -O2 -o test_gcd test_gcd.c gcd.c inputs.c
./test_gcd

kiem tra rand():
gcc -O2 -o rand_range rand_range.c
./rand_range

chay benchmark (ket qua ghi ra week1_bench.csv):
gcc -O2 -o bench bench.c gcd.c inputs.c
./bench
may minh la cpu intel co P-core va E-core nen tren windows chay kieu nay de ghim vao 1 core:
cmd /c "start /affinity 4 /wait /b bench.exe"

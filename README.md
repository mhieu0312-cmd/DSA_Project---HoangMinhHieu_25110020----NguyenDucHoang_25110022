# DSA Project - GCD (Euclid vs Binary GCD)

Nhom: Hoang Minh Hieu 25110020, Nguyen Duc Hoang 25110022

Vong 1 la cua nhom Truong Ngoc Lam 25110034 va Huynh Duc Gia Lac 25110033
repo goc: https://github.com/lamtn2910/DSA-Project---TruongNgocLam-25110034---HuynhDucGiaLac-25110033-
nhom minh lam tiep tu code vong 1 (cac folder Week1, Week2, Week 3, Week 4 la cua vong 1)

## Code vong cuoi
- src/gcd.c : euclid va binary gcd (32 bit va 64 bit)
- src/inputs.c : tao input (random, coprime, structured, fibonacci)
- tests/test_gcd.c : test

## Build
gcc -O2 -c src/gcd.c src/inputs.c

chay test:
gcc -O2 -o test_gcd tests/test_gcd.c src/gcd.c src/inputs.c
./test_gcd

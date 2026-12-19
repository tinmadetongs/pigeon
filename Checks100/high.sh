set -e
gcc -O1 -w -Ibuild/gen -Ifirmware/src tests/crow_high_test.c build/ko-host/*.o -lm -o build/crow-high
build/crow-high

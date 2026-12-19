set -e
gcc -O1 -w -Ibuild/gen -Ifirmware/src tests/crow_rates_test.c build/ko-host/*.o -lm -o build/crow-rates
build/crow-rates

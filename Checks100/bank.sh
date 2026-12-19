set -e
node web/pigeon/test-rates.mjs
gcc -O1 -w -Ibuild/gen -Ifirmware/src tests/crow_rate_bank_test.c build/ko-host/*.o -lm -o build/crow-rate-bank
build/crow-rate-bank

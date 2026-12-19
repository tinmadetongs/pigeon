set -e
gcc -O1 -w -Ibuild/gen -Ifirmware/src tests/crow_bus_test.c build/ko-host/*.o -lm -o build/crow-bus
build/crow-bus

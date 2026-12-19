set -e
gcc -O1 -w -Ibuild/gen -Ifirmware/src tests/crow_crop_test.c build/ko-host/*.o -lm -o build/crow-crop
build/crow-crop

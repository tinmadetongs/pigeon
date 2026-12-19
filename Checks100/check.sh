set -e
for test in "$@"; do
 gcc -O1 -w -DFELUCCA_SAMPLER_ONLY=1 -DFELUCCA_KO_DUAL=1 -Ibuild/gen -Ifirmware/src tests/$test.c -lm -o build/$test
 build/$test
done

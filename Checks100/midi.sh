gcc -O1 -w -DFELUCCA_SAMPLER_ONLY=1 -DFELUCCA_KO_DUAL=1 -Ibuild/gen -Ifirmware/src tests/crow_midi_test.c -lm -o build/crow-midi && build/crow-midi

set -e
python3 -c 'from pathlib import Path;import sys;sys.path.insert(0,"tools");import ko_bank as b;p=Path("build/ko-fixtures");(p/"dual-edit.kob").write_bytes(b.build(p/"minute.wav",[p/f"pad{i}.wav" for i in range(16)],bitrate=24,song2=p/"second-song.wav"))'
gcc -O1 -w -Ibuild/gen -Ifirmware/src tests/crow_clear_test.c build/ko-host/*.o -lm -o build/crow-clear
build/crow-clear

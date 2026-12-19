#!/bin/sh
# Run from the source root after preparing the 0.7 host fixtures.
set -eu
for t in crow_grid crow_sync crow_transport crow_song ko_sequence ko_arrange pigeon_workflow;do
 sh Checks100/check.sh ${t}_test >Checks100/$t.log 2>&1
done
for t in clear bus rates bank high midi pads;do sh Checks100/$t.sh >Checks100/$t.log 2>&1;done
python tests/crow_flash_test.py >Checks100/flash.log 2>&1
sh tests/run_pigeon_recovery_tests.sh >Checks100/recovery.log 2>&1

#!/bin/sh
set -eu
stock=${1:?Pass the V16 FM-1.fwsc path}
echo "d017fb65e70aca97ee29d944470c3515a74581df5c0576bf70de917c7b2b61d5  $stock" | sha256sum -c -
cmp CROW-1.0.0rv2.fwsc build/pigeon.fwsc
cc -O2 -w tests/crow_stock.c -o build/stock
build/stock "$stock" CROW-1.0.0rv2.fwsc

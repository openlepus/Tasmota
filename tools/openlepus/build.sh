#!/usr/bin/env bash
set -euo pipefail
# Build only tracked sources, without local overrides, at stable compiler paths.
root=/tmp/openlepus-c2
if [[ ! -d $root ]]; then mkdir -m 700 "$root"; fi
[[ ! -L $root && -O $root && $(stat -c %a "$root") == 700 ]]
mkdir "$root/src"
git archive HEAD | tar -x -C "$root/src"
export PLATFORMIO_CORE_DIR="$root/pio" TZ=UTC LC_ALL=C.UTF-8 PYTHONHASHSEED=0
export SOURCE_DATE_EPOCH=1797520765
export PATH="$root/pio/packages/toolchain-riscv32-esp/bin:$root/pio/tools/toolchain-riscv32-esp/bin:$PATH"
cd "$root/src"
pio run -e tasmota32c2-hy-zgcz008
cp .pio/build/tasmota32c2-hy-zgcz008/firmware.bin "$root/HY-ZGCZ008-v16.1.0-fast-r1.bin"

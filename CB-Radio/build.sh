#!/usr/bin/env bash
set -euo pipefail

root="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
out="${1:-"$root/CBRadio.app"}"
temp="$(mktemp -d)"
trap 'rm -rf -- "$temp"' EXIT
vma=0x20000280

flags=(-mcpu=cortex-m0plus -mthumb -Os -std=c11 -ffreestanding
       -fno-builtin -fno-common -fno-unwind-tables -fno-asynchronous-unwind-tables
       -DAPP_VERSION='"1.0"' -fno-jump-tables -Wall -Wextra -Werror -Werror -I "$root/../sdk")

if command -v arm-none-eabi-gcc >/dev/null && command -v arm-none-eabi-objcopy >/dev/null; then
    arm-none-eabi-gcc "${flags[@]}" -ffunction-sections -fdata-sections -nostdlib \
        -T "$root/../sdk/app.ld" -Wl,--defsym,APP_VMA="$vma",--gc-sections,--build-id=none \
        "$root/cb_radio_app.c" -lgcc -o "$temp/app.elf"
    arm-none-eabi-objcopy -O binary "$temp/app.elf" "$temp/app.bin"
else
    clang --target=arm-none-eabi "${flags[@]}" -fropi \
        -S "$root/cb_radio_app.c" -o "$temp/app.s"
    python3 "$root/../sdk/flat_thumb.py" asm "$temp/app.s" "$temp/flat.s"
    clang --target=arm-none-eabi -mcpu=cortex-m0plus -mthumb \
        -c "$temp/flat.s" -o "$temp/app.o"
    python3 "$root/../sdk/flat_thumb.py" bin "$temp/app.o" "$temp/app.bin"
fi

python3 "$root/../sdk/pack_app.py" "$temp/app.bin" "$temp/CBRadio.app" \
    --name "CB Radio" --ver 1.0 --api-min 4 --vma "$vma"
cp "$temp/CBRadio.app" "$out"

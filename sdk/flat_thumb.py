"""Extract a single relocation-free Thumb code and read-only data section."""

from pathlib import Path
import struct
import sys


def flatten_assembly(source):
    section_directives = {".text", ".section"}
    result = []
    for line in source.splitlines():
        fields = line.strip().split(maxsplit=1)
        if fields and fields[0] in section_directives:
            if fields[0] == ".text" or fields[1].startswith(".rodata"):
                line = '\t.section .text.entry,"ax",%progbits'
        result.append(line)
    return "\n".join(result) + "\n"


def extract_code(elf):
    if elf[:7] != b"\x7fELF\x01\x01\x01":
        raise ValueError("Expected little-endian ELF32")
    file_type, machine = struct.unpack_from("<HH", elf, 16)
    if (file_type, machine) != (1, 40):
        raise ValueError("Expected relocatable ARM ELF")
    section_offset = struct.unpack_from("<I", elf, 32)[0]
    entry_size, count, names_index = struct.unpack_from("<HHH", elf, 46)
    if entry_size != 40 or names_index >= count:
        raise ValueError("Unsupported ELF section table")
    sections = [
        struct.unpack_from("<10I", elf, section_offset + i * entry_size)
        for i in range(count)
    ]

    def contents(section):
        return elf[section[4]:section[4] + section[5]]

    names = contents(sections[names_index])
    code_index = None
    symbols = None
    for index, section in enumerate(sections):
        name_offset, kind, flags, _, _, size, _, _, _, _ = section
        name = names[name_offset:names.index(b"\0", name_offset)]
        if name == b".text.entry":
            code_index = index
        elif kind == 2:
            symbols = section
        elif flags & 2 and size and kind != 0x70000001:  # ARM unwind info
            raise ValueError(f"Unpacked allocated section: {name!r}")

    if code_index is None or symbols is None:
        raise ValueError("Missing .text.entry or symbol table")
    code = sections[code_index]
    if code[1] != 1 or code[2] & 7 != 6 or not 0 < code[5] <= 4096:
        raise ValueError("Invalid overlay section")
    if any(s[1] in (4, 9) and s[7] == code_index and s[5] for s in sections):
        raise ValueError("Overlay contains unresolved relocations")

    strings = contents(sections[symbols[6]])
    for offset in range(0, symbols[5], symbols[9]):
        name, value, _, info, _, index = struct.unpack_from(
            "<IIIBBH", elf, symbols[4] + offset
        )
        if strings[name:strings.index(b"\0", name)] == b"app_main":
            if value != 1 or index != code_index or (info & 15) != 2:
                raise ValueError("app_main must be Thumb code at offset 0")
            return contents(code)
    raise ValueError("Missing app_main")


if __name__ == "__main__":
    mode, source, destination = sys.argv[1:]
    if mode == "asm":
        Path(destination).write_text(flatten_assembly(Path(source).read_text()))
    elif mode == "bin":
        Path(destination).write_bytes(extract_code(Path(source).read_bytes()))
    else:
        raise SystemExit(f"Unknown mode: {mode}")

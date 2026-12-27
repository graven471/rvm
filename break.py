import struct, subprocess

base = open("test.elf", "rb").read()
n = len(base)
shoff, = struct.unpack_from("<Q", base, 40)
shnum, strndx = struct.unpack_from("<HH", base, 60)
M = 2**64 - 1
text = shoff + 64            # section 1
strh = shoff + 64 * strndx   # .shstrtab header
strsz, = struct.unpack_from("<Q", base, strh + 32)

def p(*patches):
    b = bytearray(base)
    for off, fmt, val in patches:
        struct.pack_into("<" + fmt, b, off, val)
    return bytes(b)

cases = {
    "empty": b"",
    "half_ident": base[:15],
    "short_header": base[:63],
    "one_byte_short": base[:-1],
    "shoff_max": p((40, "Q", M)),
    "shoff_off_by_one": p((40, "Q", n - 64 * shnum + 1)),
    "strndx_eq_shnum": p((62, "H", shnum)),
    "strndx_is_text": p((62, "H", 1)),
    "no_sections": p((40, "Q", 0), (60, "H", 0), (62, "H", 0)),
    "empty_at_eof": p((text + 24, "Q", n), (text + 32, "Q", 0)),
    "one_past_eof": p((text + 24, "Q", n), (text + 32, "Q", 1)),
    "wraps": p((text + 24, "Q", 1), (text + 32, "Q", M)),
    "bad_name": p((text, "I", 0xFFFFFFFF)),
    "no_final_nul": p((strh + 32, "Q", strsz - 1)),
}

for name, blob in cases.items():
    open("case.elf", "wb").write(blob)
    r = subprocess.run(["./build/sanitize/rvm", "case.elf"],
                       capture_output=True, text=True, errors="replace")
    out = r.stdout + r.stderr
    boom = r.returncode < 0 or "Sanitizer" in out or "runtime error" in out
    print(f"{name:18} rc={r.returncode} {'CRASHED' if boom else ''}")

#!/usr/bin/env python3
"""Pakuje web/index.html do src/core/webpage.h.
Uruchom po każdej zmianie strony:  python3 web/build.py"""
import gzip, pathlib

here = pathlib.Path(__file__).resolve().parent
data = gzip.compress((here / "index.html").read_bytes(), 9, mtime=0)
rows = [",".join(map(str, data[i:i + 32])) for i in range(0, len(data), 32)]
(here.parent / "src/core/webpage.h").write_text(
    "/* Plik wygenerowany przez web/build.py. Nie edytuj; zmieniaj web/index.html. */\n"
    "#ifndef webpage_h\n#define webpage_h\n#include <Arduino.h>\n"
    f"const size_t webpage_gz_len = {len(data)};\n"
    "const uint8_t webpage_gz[] PROGMEM = {\n" + ",\n".join(rows) + "\n};\n#endif\n")
print(f"index.html -> webpage.h, {len(data)} bajtów po kompresji")

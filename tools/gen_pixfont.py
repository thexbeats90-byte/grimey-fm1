#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""pixfont.h from Terminus' BDF files: gen_pixfont.py FM1_BASE/assets/fonts > pixfont.h"""
import sys
def read(path):
    out, code, rows = {}, None, None
    for ln in open(path, encoding="latin-1"):
        w = ln.split()
        if not w: continue
        if w[0] == "ENCODING": code = int(w[1])
        elif w[0] == "BITMAP": rows = []
        elif w[0] == "ENDCHAR":
            if code is not None and 32 <= code < 96: out[code] = rows
            rows = None
        elif rows is not None: rows.append(int(w[0], 16))
    return out
print("/* SPDX-License-Identifier: OFL-1.1 */\n/* Terminus Font, Copyright (C) 2020 Dimitar Toshkov Zhekov (LICENSES/Terminus-LICENSE.txt); by tools/gen_pixfont.py:\n"
      " * ASCII 32..95, a byte a row, the left pixel in bit 7 */\n#pragma once\n#include <stdint.h>")
for name, file, h in (("PF_S", "ter-u12n.bdf", 12), ("PF_B", "ter-u16b.bdf", 16)):
    g = read(sys.argv[1] + "/" + file)
    print("static const uint8_t %s[64][%d] = {" % (name, h))
    for c in range(32, 96):
        assert len(g[c]) == h
        print("    {" + ", ".join("0x%02X" % v for v in g[c]) + "},")
    print("};")

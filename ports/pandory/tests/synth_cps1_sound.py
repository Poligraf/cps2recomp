# A synthetic Final Fight ROM set for testing the classic CPS-1 sound side: a 68000 program that keeps writing a
# changing value to the sound latches, and a Z80 program that reads latch 1 and plays the YM2151 and the OKI with it.
# Every file is forged to the CRC32 game.cfg names, so the port takes the set. Usage: synth_cps1_sound.py SRC OUT.zip
import random, struct, sys, zipfile, zlib

def forge(data, target):  # 4 bytes appended so that crc32(data + them) == target
    table = []
    for i in range(256):
        c = i
        for _ in range(8):
            c = (c >> 1) ^ 0xEDB88320 if c & 1 else c >> 1
        table.append(c)
    rev = {t >> 24: i for i, t in enumerate(table)}
    crc = zlib.crc32(data) ^ 0xFFFFFFFF
    want = target ^ 0xFFFFFFFF
    idx = [0] * 4
    w = want
    for k in range(3, -1, -1):
        idx[k] = rev[w >> 24]
        w = ((w ^ table[idx[k]]) << 8) & 0xFFFFFFFF
    out = bytearray()
    c = crc
    for k in range(4):
        b = (c ^ idx[k]) & 0xFF
        out.append(b)
        c = (c >> 8) ^ table[(c ^ b) & 0xFF]
    return data + bytes(out)

def cfg_files(path):
    res = []
    for line in open(path):
        line = line.strip()
        for key in ("program", "graphics", "sound_program", "samples"):
            if line.startswith(key + " ") or line.startswith(key + "="):
                for word in line.split("=", 1)[1].split():
                    for part in word.split("+"):
                        if ":" in part:
                            n, c = part.split(":", 1)
                            res.append((key, n, int(c.split("/")[0], 16)))
    return res

src, out = sys.argv[1], sys.argv[2]
cfg = cfg_files(src + "/games/ffight/game.cfg")

# ---- the 68000 program: reset vectors, then a loop at 0x400 writing d0 to both latches, a delay between
P = bytearray(b"\x4e\x71" * (0x60000 // 2))          # (NOPs: the port reads its video_writes' places, up to 05EB84)
P[0:4] = struct.pack(">I", 0xFF8000)
P[4:8] = struct.pack(">I", 0x400)
code = [0x7000,                                      # moveq #0,d0
        0x33C0, 0x0080, 0x0180,                      # loop: move.w d0,$800180 (the request latch)
        0x33C0, 0x0080, 0x0188,                      #       move.w d0,$800188 (the music volume latch)
        0x5240,                                      #       addq.w #1,d0
        0x323C, 0x00F7,                              #       move.w #247,d1
        0x51C9, 0xFFFE,                              # dly:  dbra d1,dly
        0x6000, 0x0000]                              #       bra loop
bra_at = 0x400 + 2 * 12
code[13] = (0x402 - (bra_at + 2)) & 0xFFFF
for i, w in enumerate(code):
    P[0x400 + 2 * i:0x402 + 2 * i] = struct.pack(">H", w)
even, odd = bytes(P[0::2]), bytes(P[1::2])

# ---- the Z80 program (the classic CPS-1's map: F000/F001 the YM2151, F002 the OKI, F008 latch 1)
def ym(reg, val):
    return [0x3E, reg, 0x32, 0x00, 0xF0, 0x3E, val, 0x32, 0x01, 0xF0]
Z = [0xF3, 0x31, 0xF0, 0xD7]                         # di; ld sp,$D7F0
Z += ym(0x20, 0xC7)                                  # channel 0: both sides, algorithm 7
for base, val in ((0x40, 0x01), (0x60, 0x08), (0x80, 0x1F), (0xE0, 0x0F)):
    for op in range(4):
        Z += ym(base + 8 * op, val)
loop = len(Z)
Z += [0x3A, 0x08, 0xF0, 0x47]                        # loop: ld a,($F008); ld b,a
Z += [0x3E, 0x28, 0x32, 0x00, 0xF0, 0x78, 0x32, 0x01, 0xF0]            # KC (the note) = the latch
Z += [0x3E, 0x30, 0x32, 0x00, 0xF0, 0x78, 0x07, 0x07, 0x32, 0x01, 0xF0]  # KF = the latch << 2
Z += ym(0x08, 0x00) + ym(0x08, 0x78)                 # key off, key on
oki = [0x78, 0xE6, 0x07, 0xF6, 0x81, 0x32, 0x02, 0xF0,   # ld a,b; and 7; or $81; ld ($F002),a (a phrase)
       0x3E, 0x10, 0x32, 0x02, 0xF0]                 # ld a,$10; ld ($F002),a (its first voice)
Z += [0x78, 0xE6, 0x0F, 0x20, len(oki)] + oki        # ld a,b; and $0F; jr nz,skip
Z += [0x0E, 0x60, 0x0D, 0x20, 0xFD]                  # skip: ld c,$60; dl: dec c; jr nz,dl
Z += [0xC3, loop & 0xFF, loop >> 8]                  # jp loop
S = bytes(Z) + bytes(0x10000 - len(Z))

random.seed(7)
with zipfile.ZipFile(out, "w") as zf:
    for kind, name, crc in cfg:
        if name == "ff_36.11f":
            data = even
        elif name == "ff_42.11h":
            data = odd
        elif name == "ff_09.12b":
            data = S
        elif kind == "samples":
            data = bytes(random.getrandbits(8) for _ in range(0x20000))
        else:
            data = bytes(random.getrandbits(8) for _ in range(4096))
        d = forge(data, crc)
        assert zlib.crc32(d) & 0xFFFFFFFF == crc, name
        zf.writestr(name, d)
print("wrote", out)

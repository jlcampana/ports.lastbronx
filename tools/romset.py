#!/usr/bin/env python3
"""Monta las regiones de ROM de Last Bronx (Model 2B CRX) desde un zip de MAME.

Uso: tools/romset.py <lastbrnx.zip> <dir_salida> [--version export|us|jp]

Comprueba el SHA1 de cada ROM y escribe una imagen por región, tal como la ve
el i960 (palabras de 32 bits little-endian). Ver docs/roms.md.
"""
import argparse, hashlib, os, sys, zipfile

PROG = {  # (rom 15 -> bits 0-15, rom 16 -> bits 16-31)
    'export': [('epr-19061a.15', 'fa63081b0aa6f02c3d197485865ee38e9c78b43d'),
               ('epr-19062a.16', 'a85ca36a537ba21d11ef3cfdf914c2c93ac5e68f')],
    'us':     [('epr-19059a.15', 'c6b7a5788617faff6cf612a824b29a9474db87f3'),
               ('epr-19060a.16', 'a0904c97234f218caf489dc55e33082e453791a0')],
    'jp':     [('epr-19046a.15', 'e57320ac3abac54b7b5278596979746ed1856188'),
               ('epr-19047a.16', '87214f285a7bf67fbd824f2190cb9b2daf408193')],
}
# región: [(offset, rom_bits0-15, rom_bits16-31)] para ROM_LOAD32_WORD,
#         o [(offset, rom)] para regiones de 16 bits (68000, big-endian).
DATA = {
    'main_data': (0x1000000, [(0x000000, ('mpr-19050.11', 'abdf7aa4c594f0916d4335c70fdd67dc6b1f4630'),
                                         ('mpr-19051.12', 'bec22f657c6d939c095b99ca9c6eb44b9683fd72')),
                              (0x800000, ('mpr-19048.9',  'cc5f8e61fee07aa4fc5bfe2d011088ee523c77c2'),
                                         ('mpr-19049.10', '5955885ad2bfd69d7a2c4e1d1df907aca41fbdd0'))]),
    'polygons':  (0x800000,  [(0x000000, ('mpr-19052.17', 'b393af96522306dc2e055aea1e837979f41940d4'),
                                         ('mpr-19053.21', '950a92209b7c24f66db62c31627a1f1d52721f1e'))]),
    'textures':  (0x800000,  [(0x000000, ('mpr-19055.27', '99c49fe135dc46fa861337b5bac654ae8478778a'),
                                         ('mpr-19054.25', 'f618e2b9b26a1f7eccebfc8f8e17ef8ad9029be8'))]),
    'audiocpu':  (0x80000,   [(0x000000, ('mpr-19056.31', 'baa039cd86650b6cd81f295916c4d256e60cb29c'))]),
    'samples':   (0x800000,  [(0x000000, ('mpr-19057.32', 'aa008f83e1eff0daafe01944248ebae6054cee9f')),
                              (0x400000, ('mpr-19058.34', '7c89cba757bd58747ed0d633b2fe7ef559fcd15e'))]),
}

def find(z, name):
    """Busca la ROM por nombre (con o sin prefijo epr-/mpr- y subcarpeta)."""
    short = name.replace('epr-', 'ep').replace('mpr-', 'mp')
    for info in z.infolist():
        base = info.filename.rsplit('/', 1)[-1]
        if base in (name, short):
            return info
    return None

def load(zips, name, sha):
    for z in zips:
        info = find(z, name)
        if info:
            d = z.read(info)
            if hashlib.sha1(d).hexdigest() == sha:
                return d
    sys.exit(f'falta {name} (sha1 {sha}) o no coincide')

def interleave32(lo, hi):
    out = bytearray(len(lo) * 2)
    out[0::4], out[1::4], out[2::4], out[3::4] = lo[0::2], lo[1::2], hi[0::2], hi[1::2]
    return out

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('zips', nargs='+', help='zip(s) de MAME: lastbrnx.zip y, si hace falta, el de la versión')
    ap.add_argument('-o', '--out', required=True)
    ap.add_argument('--version', choices=PROG, default='export')
    a = ap.parse_args()
    zips = [zipfile.ZipFile(p) for p in a.zips]
    os.makedirs(a.out, exist_ok=True)

    (n0, s0), (n1, s1) = PROG[a.version]
    prog = interleave32(load(zips, n0, s0), load(zips, n1, s1))
    open(os.path.join(a.out, 'maincpu.bin'), 'wb').write(prog)

    for region, (size, parts) in DATA.items():
        buf = bytearray(b'\xff' * size)
        for off, *roms in parts:
            if len(roms) == 2:
                d = interleave32(load(zips, *roms[0]), load(zips, *roms[1]))
            else:
                d = load(zips, *roms[0])
            buf[off:off + len(d)] = d
        open(os.path.join(a.out, region + '.bin'), 'wb').write(buf)
    print(f'regiones escritas en {a.out} (programa: {a.version})')

if __name__ == '__main__':
    main()

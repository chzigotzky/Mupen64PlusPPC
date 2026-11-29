#!/usr/bin/env python3
"""Generate tests/out/rice_layout_test.cpp: dumps every field of the Rice
structs overlaid on N64 words. N64 memory is built like mupen64plus-core keeps
it (host-native 32-bit words), so the output must be identical on little- and
big-endian hosts."""
import os
import re
import sys

sys.path.insert(0, os.path.dirname(__file__))
import gen_be_structs as g

SRC = os.path.join(os.path.dirname(__file__), '..', 'mupen64plus-video-rice', 'src')
STRUCTS = [
    ('UcodeDefs.h', ['Gwords', 'GGBI0_Tri1', 'GGBI2_Tri1', 'GGBI2_Tri2', 'GGBI0_Ln3DTri2', 'GGBI1_Tri2',
                     'GGBI2_Line3D', 'GGBI0_Vtx', 'GGBI1_Vtx', 'GGBI2_Vtx', 'GSetImg', 'GSetColor', 'GGBI0_Dlist',
                     'GGBI0_Matrix', 'GGBI0_PopMatrix', 'GGBI2_Matrix', 'GGBI0_MoveWord', 'GGBI2_MoveWord',
                     'GTexture', 'Gloadtile', 'Gsettile', 'Gtexrect']),
    ('RSP_S2DEX.h', ['uObjTxtrBlock', 'uObjTxtrTile', 'uObjTxtrTLUT', 'uObjSprite', 'uObjMtx', 'uObjSubMtx',
                     'uObjBg', 'uObjScaleBg']),
    ('RSP_Parser.h', ['SpriteStruct', 'RDP_OtherMode', 'RDP_BlenderSetting']),
    ('RSP_GBI_Sprite2D.h', ['PuzzleMasterSprite']),
    ('typedefs.h', ['FiddledVtx', 'N64VtxPD', 'TLITVERTEX', 'LITVERTEX', 'EXTERNAL_VERTEX', 'Light']),
    ('RenderBase.cpp', ['RS_Vtx_XYZ', 'RS_Vtx_Color']),
]


def full_definition(text, name):
    a, b = g.find_struct(text, name)
    start = max(text.rfind('\ntypedef', 0, a), text.rfind('\nstruct', 0, a)) + 1
    end = text.index(';', b) + 1
    return text[start:end]


def float_paths(items, prefix=''):
    out = []
    for it in items:
        if isinstance(it, g.Field):
            if it.ctype == 'float' and it.name:
                if '[' in it.decl:
                    k = int(re.search(r'\[(\d+)\]', it.decl).group(1))
                    out += ['%s%s[%d]' % (prefix, it.name, i) for i in range(k)]
                else:
                    out.append(prefix + it.name)
        else:
            out += float_paths(it.items, prefix + (it.name + '.' if it.name else ''))
    return out


floats = set()


def main():
    defs, fields = [], []
    for fname, names in STRUCTS:
        text = open(os.path.join(SRC, fname)).read()
        for n in names:
            d = full_definition(text, n)
            if d.lstrip().startswith('struct') and not d.lstrip().startswith('struct ' + n):
                raise SystemExit('bad definition for ' + n)
            defs.append(d)
            body = text[slice(*g.find_struct(text, n))]
            if '#ifdef RICE_BIG_ENDIAN' in body:
                body = body.split('#else', 1)[1].rsplit('#endif', 1)[0]
            items = g.parse_items(g.strip_comments(body))
            for p in g.leaf_paths(items):
                fields.append((n, p))
            floats.update((n, p) for p in float_paths(items))
    out = ['#include <cstdio>', '#include <cstring>',
           'typedef unsigned char uint8; typedef unsigned char uchar; typedef signed char s8; typedef int s32; typedef unsigned int u32; typedef unsigned char u8;',
           'typedef unsigned short uint16; typedef unsigned int uint32; typedef unsigned long long uint64;',
           'typedef unsigned int COLOR; typedef struct { float u, v; } TexCord;',
           '#include "RiceEndian.h"']
    out += defs
    out += ['static unsigned int mem[64];',
            'static void fill(unsigned seed) { for (int i = 0; i < 64; ++i) {',
            '  unsigned w = 0; for (int k = 0; k < 4; ++k) w = (w << 8) | ((seed + 4 * i + k) * 37u + 11u) & 0xFF; mem[i] = w; } }',
            'int main() {']
    for seed in (0, 101):
        out.append('fill(%d);' % seed)
        for n, p in fields:
            if n == 'RDP_BlenderSetting':
                # Rice reads it through a cast of a uint16 (the blender bits)
                ref = '({ static unsigned short b16[2]; b16[0] = (unsigned short)mem[1]; (*(%s*)b16).%s; })' % (n, p)
            elif (n, p) in floats:
                ref = '({ float f_ = (*(%s*)mem).%s; unsigned u_; memcpy(&u_, &f_, 4); u_; })' % (n, p)
            else:
                ref = '(*(%s*)mem).%s' % (n, p)
            if (n, p) in (('RDP_OtherMode', '_u64'),) or p.startswith(('dummy', 'padding')):
                continue  # 64-bit view / padding: not used by Rice
            out.append('printf("%%s %%s %%lld\\n", "%s", "%s", (long long)(%s));' % (n, p, ref))
    out.append('return 0; }')
    os.makedirs(os.path.join(os.path.dirname(__file__), 'out'), exist_ok=True)
    open(os.path.join(os.path.dirname(__file__), 'out', 'rice_layout_test.cpp'), 'w').write('\n'.join(out) + '\n')
    print('%d fields' % len(fields))


if __name__ == '__main__':
    main()

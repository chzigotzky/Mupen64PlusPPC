#!/usr/bin/env python3
"""Generate big-endian variants of structs overlaid on 32-bit N64 words.

For every selected struct the members are grouped into 32-bit units (plain
members and unsigned-int bitfields). On a big-endian host the members of each
unit are emitted in reverse order, nested unions/structs are transformed
recursively. The original body is kept for little-endian hosts:

    struct X {
    #ifdef RICE_BIG_ENDIAN
        <reversed>
    #else
        <original>
    #endif
    };

Usage: gen_be_structs.py FILE NAME [NAME ...]   (rewrites FILE in place)
       gen_be_structs.py --fields FILE NAME ...  (prints leaf field paths, for tests)
NAME is the struct tag or typedef name.
"""
import re
import sys

SIZES = {
    'uint8': 8, 'u8': 8, 's8': 8, 'char': 8, 'uchar': 8, 'unsigned char': 8, 'signed char': 8, 'bool': 8,
    'short': 16, 'uint16': 16, 's16': 16, 'u16': 16, 'unsigned short': 16, 'signed short': 16,
    'int': 32, 'uint32': 32, 'u32': 32, 's32': 32, 'unsigned int': 32, 'unsigned': 32, 'signed int': 32,
    'float': 32, 'COLOR': 32, 'DWORD': 32, 'TexCord': 64,
    'uint64': 64, 'long long int': 64, 'long long': 64, 'double': 64, 'unsigned long long': 64,
}
GUARD = 'RICE_BIG_ENDIAN'


def strip_comments(s):
    s = re.sub(r'/\*.*?\*/', ' ', s, flags=re.S)
    return re.sub(r'//[^\n]*', ' ', s)


class Field:
    def __init__(self, ctype, name, bits, decl):
        self.ctype, self.name, self.bits, self.decl = ctype, name, bits, decl


class Agg:
    def __init__(self, kind, items, name):
        self.kind, self.items, self.name = kind, items, name

    @property
    def bits(self):
        sizes = [i.bits for i in self.items]
        return max(sizes) if self.kind == 'union' else sum(sizes)


def parse_items(body):
    """body: text between the braces of a struct/union (comments stripped)."""
    items, pos = [], 0
    tok = re.compile(r'\s*(union|struct)\s*\{|\s*([^;{}]+);', re.S)
    while True:
        m = tok.match(body, pos)
        if not m:
            if body[pos:].strip():
                raise ValueError('cannot parse: %r' % body[pos:pos + 80])
            return items
        if m.group(1):
            kind = m.group(1)
            depth, i = 1, m.end()
            while depth:
                depth += {'{': 1, '}': -1}.get(body[i], 0)
                i += 1
            inner = body[m.end():i - 1]
            rest = re.match(r'\s*(\w*)\s*;', body[i:])
            name = rest.group(1)
            items.append(Agg(kind, parse_items(inner), name))
            pos = i + rest.end()
        else:
            decl = ' '.join(m.group(2).split())
            pos = m.end()
            bf = re.match(r'^((?:unsigned|signed)\s+int|unsigned|int|uint32)(?:\s+(\w+))?\s*:\s*(\d+)$', decl)
            if bf and bf.group(1).strip() in ('unsigned int', 'unsigned', 'int', 'signed int', 'uint32'):
                items.append(Field(bf.group(1).strip(), bf.group(2) or None, int(bf.group(3)), decl))
                continue
            dm = re.match(r'^((?:const\s+)?(?:unsigned\s+|signed\s+)?(?:long\s+long\s+int|long\s+long|\w+))\s+(.+)$', decl)
            if not dm:
                raise ValueError('cannot parse decl: %r' % decl)
            ctype, names = dm.group(1), dm.group(2)
            if ctype not in SIZES:
                raise ValueError('unknown type %r in %r' % (ctype, decl))
            for n in [x.strip() for x in names.split(',')]:
                am = re.match(r'^(\w+)\s*\[\s*(\d+)\s*\]$', n)
                if am:
                    items.append(Field(ctype, am.group(1), SIZES[ctype] * int(am.group(2)), '%s %s[%s]' % (ctype, am.group(1), am.group(2))))
                else:
                    items.append(Field(ctype, n, SIZES[ctype], '%s %s' % (ctype, n)))


def units(items, where):
    """Split items into consecutive groups of exactly 32 bits (or one item >= 32)."""
    out, cur, acc = [], [], 0
    for it in items:
        b = it.bits
        if acc == 0 and b >= 32:
            if b % 32:
                raise ValueError('%s: member of %d bits' % (where, b))
            out.append([it])
            continue
        # plain (non-bitfield) members need natural alignment inside the unit
        if isinstance(it, Field) and ':' not in it.decl and acc % b:
            raise ValueError('%s: misaligned member %s' % (where, it.decl))
        cur.append(it)
        acc += b
        if acc == 32:
            out.append(cur)
            cur, acc = [], 0
        elif acc > 32:
            raise ValueError('%s: unit overflows 32 bits at %s' % (where, getattr(it, 'decl', it.kind)))
    if cur:
        raise ValueError('%s: trailing %d bits do not fill a 32-bit unit' % (where, acc))
    return out


def emit(items, indent, where):
    lines = []
    for unit in units(items, where):
        for it in reversed(unit):
            if isinstance(it, Field):
                lines.append('%s%s;' % (indent, it.decl))
            else:
                lines.append('%s%s {' % (indent, it.kind))
                if it.kind == 'union':
                    for sub in it.items:
                        if isinstance(sub, Agg):
                            lines.append('%s    %s {' % (indent, sub.kind))
                            lines += emit(sub.items, indent + '        ', where + '.' + (sub.name or '?'))
                            lines.append('%s    }%s;' % (indent, (' ' + sub.name) if sub.name else ''))
                        else:
                            lines.append('%s    %s;' % (indent, sub.decl))
                else:
                    lines += emit(it.items, indent + '    ', where + '.' + (it.name or '?'))
                lines.append('%s}%s;' % (indent, (' ' + it.name) if it.name else ''))
    return lines


def find_struct(text, name):
    """Return (start_of_body, end_of_body) of the struct named NAME."""
    pats = [r'(?:typedef\s+)?(?:struct|union)\s+%s\s*\{' % re.escape(name),
            r'typedef\s+(?:struct|union)\s*\{']
    m = re.search(pats[0], text)
    if m:
        open_brace = m.end() - 1
    else:
        # typedef struct { ... } NAME;
        for m2 in re.finditer(pats[1], text):
            ob = m2.end() - 1
            depth, i = 1, ob + 1
            while depth:
                depth += {'{': 1, '}': -1}.get(text[i], 0)
                i += 1
            if re.match(r'\s*%s\b' % re.escape(name), text[i:]):
                open_brace = ob
                break
        else:
            raise ValueError('struct %s not found' % name)
    depth, i = 1, open_brace + 1
    while depth:
        depth += {'{': 1, '}': -1}.get(text[i], 0)
        i += 1
    return open_brace + 1, i - 1


def leaf_paths(items, prefix=''):
    out = []
    for it in items:
        if isinstance(it, Field):
            if it.name and it.ctype in SIZES and it.ctype != 'TexCord':
                if '[' in it.decl:
                    n = int(re.search(r'\[(\d+)\]', it.decl).group(1))
                    out += ['%s%s[%d]' % (prefix, it.name, k) for k in range(n)]
                else:
                    out.append(prefix + it.name)
        else:
            out += leaf_paths(it.items, prefix + (it.name + '.' if it.name else ''))
    return out


def main():
    args = sys.argv[1:]
    if args and args[0] == '--fields':
        path, names = args[1], args[2:]
        text = open(path).read()
        for n in names:
            a, b = find_struct(text, n)
            body = text[a:b]
            if '#ifdef ' + GUARD in body:
                body = body.split('#else', 1)[1].rsplit('#endif', 1)[0]
            for p in leaf_paths(parse_items(strip_comments(body))):
                print('%s %s' % (n, p))
        return
    path, names = args[0], args[1:]
    text = open(path).read()
    for n in names:
        a, b = find_struct(text, n)
        body = text[a:b]
        if '#ifdef ' + GUARD in body:
            print('%s: %s already converted' % (path, n))
            continue
        items = parse_items(strip_comments(body))
        be = emit(items, '    ', n)
        new = '\n#ifdef %s\n    /* big-endian host: members of each 32-bit word reversed */\n%s\n#else%s#endif\n' % (
            GUARD, '\n'.join(be), body if body.startswith('\n') else '\n' + body)
        text = text[:a] + new + text[b:]
        print('%s: %s converted (%d units)' % (path, n, len(units(items, n))))
    open(path, 'w').write(text)


if __name__ == '__main__':
    main()

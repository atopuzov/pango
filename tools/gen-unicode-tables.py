#!/usr/bin/env python3
"""Generate pango/pango-unicode-tables.h from the Unicode Character Database.

Usage: gen-unicode-tables.py UCD-DIRECTORY OUTPUT-FILE

UCD-DIRECTORY must contain these files: UnicodeData.txt, LineBreak.txt,
EastAsianWidth.txt, CaseFolding.txt, SpecialCasing.txt, Scripts.txt,
PropertyValueAliases.txt, BidiMirroring.txt.

The tables give the same results as GLib 2.90 (Unicode 17.0.0) for the
functions that Pango uses. The rules follow glib/gen-unicode-tables.pl.
Python standard library only.
"""
import os
import re
import sys

# Line break classes, in the order of GLib's GUnicodeBreakType.
BREAK_ORDER = [
    'BK', 'CR', 'LF', 'CM', 'SG', 'ZW', 'IN', 'GL', 'CB', 'SP', 'BA', 'BB',
    'B2', 'HY', 'NS', 'OP', 'CL', 'QU', 'EX', 'ID', 'NU', 'IS', 'SY', 'AL',
    'PR', 'PO', 'SA', 'AI', 'XX', 'NL', 'WJ', 'JL', 'JV', 'JT', 'H2', 'H3',
    'CP', 'CJ', 'HL', 'RI', 'EB', 'EM', 'ZWJ', 'AK', 'AP', 'AS', 'VF', 'VI',
    'HH',
]
BREAK_INDEX = {name: i for i, name in enumerate(BREAK_ORDER)}

LAST_CHAR = 0x10FFFF

# General categories, in the order of GLib's GUnicodeType.
TYPE_ORDER = [
    'Cc', 'Cf', 'Cn', 'Co', 'Cs', 'Ll', 'Lm', 'Lo', 'Lt', 'Lu', 'Mc', 'Me',
    'Mn', 'Nd', 'Nl', 'No', 'Pc', 'Pd', 'Pe', 'Pf', 'Pi', 'Po', 'Ps', 'Sc',
    'Sk', 'Sm', 'So', 'Zl', 'Zp', 'Zs',
]
TYPE_INDEX = {name: i for i, name in enumerate(TYPE_ORDER)}

# ISO 15924 tags in the order of the script numbers. This is the order of
# GUnicodeScript in GLib 2.90 (glib/guniprop.c, iso15924_tags). The
# script number 61 is 'Zzzz' (unknown). New scripts are added at the end.
SCRIPT_TAGS = [
    'Zyyy', 'Zinh', 'Arab', 'Armn', 'Beng', 'Bopo', 'Cher', 'Copt',
    'Cyrl', 'Dsrt', 'Deva', 'Ethi', 'Geor', 'Goth', 'Grek', 'Gujr',
    'Guru', 'Hani', 'Hang', 'Hebr', 'Hira', 'Knda', 'Kana', 'Khmr',
    'Laoo', 'Latn', 'Mlym', 'Mong', 'Mymr', 'Ogam', 'Ital', 'Orya',
    'Runr', 'Sinh', 'Syrc', 'Taml', 'Telu', 'Thaa', 'Thai', 'Tibt',
    'Cans', 'Yiii', 'Tglg', 'Hano', 'Buhd', 'Tagb', 'Brai', 'Cprt',
    'Limb', 'Osma', 'Shaw', 'Linb', 'Tale', 'Ugar', 'Talu', 'Bugi',
    'Glag', 'Tfng', 'Sylo', 'Xpeo', 'Khar', 'Zzzz', 'Bali', 'Xsux',
    'Phnx', 'Phag', 'Nkoo', 'Kali', 'Lepc', 'Rjng', 'Sund', 'Saur',
    'Cham', 'Olck', 'Vaii', 'Cari', 'Lyci', 'Lydi', 'Avst', 'Bamu',
    'Egyp', 'Armi', 'Phli', 'Prti', 'Java', 'Kthi', 'Lisu', 'Mtei',
    'Sarb', 'Orkh', 'Samr', 'Lana', 'Tavt', 'Batk', 'Brah', 'Mand',
    'Cakm', 'Merc', 'Mero', 'Plrd', 'Shrd', 'Sora', 'Takr', 'Bass',
    'Aghb', 'Dupl', 'Elba', 'Gran', 'Khoj', 'Sind', 'Lina', 'Mahj',
    'Mani', 'Mend', 'Modi', 'Mroo', 'Nbat', 'Narb', 'Perm', 'Hmng',
    'Palm', 'Pauc', 'Phlp', 'Sidd', 'Tirh', 'Wara', 'Ahom', 'Hluw',
    'Hatr', 'Mult', 'Hung', 'Sgnw', 'Adlm', 'Bhks', 'Marc', 'Newa',
    'Osge', 'Tang', 'Gonm', 'Nshu', 'Soyo', 'Zanb', 'Dogr', 'Gong',
    'Rohg', 'Maka', 'Medf', 'Sogo', 'Sogd', 'Elym', 'Nand', 'Hmnp',
    'Wcho', 'Chrs', 'Diak', 'Kits', 'Yezi', 'Cpmn', 'Ougr', 'Tnsa',
    'Toto', 'Vith', 'Zmth', 'Kawi', 'Nagm', 'Todr', 'Gara', 'Tutg',
    'Sunu', 'Gukh', 'Krai', 'Onao', 'Sidt', 'Tols', 'Tayo', 'Berf',
]
SCRIPT_INDEX = {tag: i for i, tag in enumerate(SCRIPT_TAGS)}
SCRIPT_UNKNOWN = SCRIPT_INDEX['Zzzz']


def read_lines(path):
    with open(path, encoding='utf-8') as f:
        for line in f:
            line = line.split('#', 1)[0].strip()
            if line:
                yield line


def parse_code_range(text):
    m = re.fullmatch(r'([0-9A-F]+)(?:\.\.([0-9A-F]+))?', text.strip())
    if not m:
        raise ValueError('bad code point range: %r' % text)
    start = int(m.group(1), 16)
    end = int(m.group(2), 16) if m.group(2) else start
    return start, end


def read_unicode_data(path):
    """Return (types, upper, lower) lists of size 0x110000 and a dict."""
    types = ['Cn'] * (LAST_CHAR + 1)
    upper = [0] * (LAST_CHAR + 1)
    lower = [0] * (LAST_CHAR + 1)
    range_start = None
    with open(path, encoding='utf-8') as f:
        for line in f:
            fields = line.rstrip('\n').split(';')
            if len(fields) != 15:
                continue
            code = int(fields[0], 16)
            name = fields[1]
            if name.endswith(', First>'):
                range_start = code
                continue
            first = code
            if name.endswith(', Last>'):
                first = range_start
            for c in range(first, code + 1):
                types[c] = fields[2]
                upper[c] = int(fields[12], 16) if fields[12] else 0
                lower[c] = int(fields[13], 16) if fields[13] else 0
    return types, upper, lower


def read_break_classes(path, types):
    props = [None] * (LAST_CHAR + 1)
    for line in read_lines(path):
        code, prop = [x.strip() for x in line.split(';')]
        start, end = parse_code_range(code)
        for c in range(start, end + 1):
            props[c] = prop
    # Code points without an entry: assigned ones are AL, others XX.
    for c in range(LAST_CHAR + 1):
        if props[c] is None:
            props[c] = 'XX' if types[c] == 'Cn' else 'AL'
    return props


def read_script_aliases(path):
    """Return a dict from long script name (lower case) to ISO tag."""
    names = {}
    for line in read_lines(path):
        fields = [x.strip() for x in line.split(';')]
        if fields[0] != 'sc':
            continue
        tag, long_name = fields[1], fields[2]
        names[long_name.lower()] = tag
        for alias in fields[3:]:
            names.setdefault(alias.lower(), tag)
    return names


def read_scripts(path, aliases):
    scripts = [SCRIPT_UNKNOWN] * (LAST_CHAR + 1)
    for line in read_lines(path):
        code, name = [x.strip() for x in line.split(';')]
        tag = aliases[name.lower()]
        index = SCRIPT_INDEX[tag]
        start, end = parse_code_range(code)
        for c in range(start, end + 1):
            scripts[c] = index
    return scripts


def read_mirroring(path):
    pairs = []
    for line in read_lines(path):
        a, b = [int(x, 16) for x in line.split(';')]
        pairs.append((a, b))
    pairs.sort()
    return pairs


def read_wide(path):
    ranges = []
    for line in read_lines(path):
        code, width = [x.strip() for x in line.split(';')]
        if width not in ('W', 'F'):
            continue
        start, end = parse_code_range(code)
        if ranges and ranges[-1][1] + 1 == start:
            ranges[-1][1] = end
        else:
            ranges.append([start, end])
    return ranges


def utf8_escape(codes):
    out = ''
    for c in codes:
        for b in chr(c).encode('utf-8', 'surrogatepass'):
            out += '\\x%02x' % b
    return out


def c_string(codes):
    # Split after each escape so that C does not join hex digits.
    return '"' + utf8_escape(codes) + '"'


def read_special_casing(path, types):
    """Return unconditional (lower, upper) full mappings for letters.

    GLib keeps these for Lu (lower), Ll (upper) and Lt (lower and upper).
    """
    special_lower = {}
    special_upper = {}
    for line in read_lines(path):
        fields = [x.strip() for x in line.split(';')]
        code = int(fields[0], 16)
        if len(fields) > 4 and fields[4]:
            continue  # conditional: handled in code (not supported)
        lower = [int(x, 16) for x in fields[1].split()]
        upper = [int(x, 16) for x in fields[3].split()]
        t = types[code]
        if t == 'Lu':
            special_lower[code] = lower
        elif t == 'Ll':
            special_upper[code] = upper
        elif t == 'Lt':
            special_lower[code] = lower
            special_upper[code] = upper
    return special_lower, special_upper


def write_two_stage(w, name, values):
    """Write a table for all code points as 256-entry pages."""
    pages = []
    page_index = {}
    index = []
    for base in range(0, LAST_CHAR + 1, 256):
        page = tuple(values[base:base + 256])
        if page not in page_index:
            page_index[page] = len(pages)
            pages.append(page)
        index.append(page_index[page])
    w('static const uint8_t pb_%s_page_data[%d][256] = {\n' % (name, len(pages)))
    for page in pages:
        w('  {' + ','.join(str(x) for x in page) + '},\n')
    w('};\n\n')
    w('static const uint16_t pb_%s_page_index[%d] = {\n' % (name, len(index)))
    for i in range(0, len(index), 16):
        w('  ' + ','.join(str(x) for x in index[i:i + 16]) + ',\n')
    w('};\n\n')


def main():
    if len(sys.argv) != 3:
        print(__doc__)
        return 2
    ucd, out_path = sys.argv[1:]
    version = None
    with open(os.path.join(ucd, 'LineBreak.txt'), encoding='utf-8') as f:
        m = re.match(r'# LineBreak-([0-9.]+)\.txt', f.readline())
        version = m.group(1)

    types, upper, lower = read_unicode_data(os.path.join(ucd, 'UnicodeData.txt'))
    breaks = read_break_classes(os.path.join(ucd, 'LineBreak.txt'), types)
    wide = read_wide(os.path.join(ucd, 'EastAsianWidth.txt'))
    mirror = read_mirroring(os.path.join(ucd, 'BidiMirroring.txt'))
    sp_lower, sp_upper = read_special_casing(os.path.join(ucd, 'SpecialCasing.txt'), types)

    # Simple upper and lower case mappings, as GLib returns them.
    simple_upper = {}
    simple_lower = {}
    title = []  # (title, upper, lower) for Lt
    for c in range(LAST_CHAR + 1):
        t = types[c]
        if t == 'Ll' and upper[c]:
            simple_upper[c] = upper[c]
        elif t == 'Lu' and lower[c]:
            simple_lower[c] = lower[c]
        elif t == 'Lt':
            title.append((c, upper[c], lower[c]))

    # Case folding: C and F entries that are not the same as tolower().
    fold = []
    for line in read_lines(os.path.join(ucd, 'CaseFolding.txt')):
        fields = [x.strip() for x in line.split(';')]
        code = int(fields[0], 16)
        status = fields[1]
        if status in ('S', 'T'):
            continue
        values = [int(x, 16) for x in fields[2].split()]
        if len(values) == 1 and code not in sp_lower and code not in sp_upper \
                and types[code] != 'Cn':
            t = types[code]
            if t == 'Ll':
                low = code
            elif t == 'Lt':
                low = lower[code]
            elif t == 'Lu':
                low = lower[code]
            else:
                low = code
            if low == values[0]:
                continue
        fold.append((code, values))
    fold.sort()

    aliases = read_script_aliases(os.path.join(ucd, 'PropertyValueAliases.txt'))
    scripts = read_scripts(os.path.join(ucd, 'Scripts.txt'), aliases)
    type_values = [TYPE_INDEX[t] for t in types]
    break_values = [BREAK_INDEX[b] for b in breaks]

    o = []
    w = o.append
    w('/* This file is generated by tools/gen-unicode-tables.py. DO NOT EDIT.\n'
      ' * Unicode data version %s. */\n\n' % version)
    w('#pragma once\n\n#include <stdint.h>\n\n')
    w('#define PB_UNICODE_DATA_VERSION "%s"\n\n' % version)
    w('#define PB_UNICODE_LAST_CHAR 0x%X\n\n' % LAST_CHAR)

    for name, values in (('break', break_values), ('type', type_values),
                         ('script', scripts)):
        write_two_stage(w, name, values)

    w('static const char pb_script_tags[%d][5] = {\n' % len(SCRIPT_TAGS))
    for i in range(0, len(SCRIPT_TAGS), 8):
        w('  ' + ' '.join('"%s",' % t for t in SCRIPT_TAGS[i:i + 8]) + '\n')
    w('};\n\n')

    def pack(tag):
        return (ord(tag[0]) << 24) | (ord(tag[1]) << 16) | (ord(tag[2]) << 8) | ord(tag[3])

    w('/* Sorted by tag. */\n')
    w('struct PbUnicodeScriptTag { uint32_t tag; int script; };\n')
    w('static const struct PbUnicodeScriptTag pb_script_by_tag[%d] = {\n' % len(SCRIPT_TAGS))
    by_tag = sorted((pack(t), i) for i, t in enumerate(SCRIPT_TAGS))
    for i in range(0, len(by_tag), 4):
        w('  ' + ' '.join('{0x%08X, %d},' % x for x in by_tag[i:i + 4]) + '\n')
    w('};\n\n')

    w('struct PbUnicodeInterval { uint32_t start, end; };\n\n')
    w('static const struct PbUnicodeInterval pb_unicode_wide[%d] = {\n' % len(wide))
    for s, e in wide:
        w('  {0x%04X, 0x%04X},\n' % (s, e))
    w('};\n\n')

    w('struct PbUnicodeMap { uint32_t from, to; };\n\n')
    w('static const struct PbUnicodeMap pb_mirror[%d] = {\n' % len(mirror))
    for k, v in mirror:
        w('  {0x%04X, 0x%04X},\n' % (k, v))
    w('};\n\n')
    for name, table in (('simple_upper', simple_upper), ('simple_lower', simple_lower)):
        items = sorted(table.items())
        w('static const struct PbUnicodeMap pb_%s[%d] = {\n' % (name, len(items)))
        for k, v in items:
            w('  {0x%04X, 0x%04X},\n' % (k, v))
        w('};\n\n')

    w('/* Titlecase letters (Lt): title, upper, lower. */\n')
    w('static const uint32_t pb_title_table[%d][3] = {\n' % len(title))
    for t, u, l in title:
        w('  {0x%04X, 0x%04X, 0x%04X},\n' % (t, u, l))
    w('};\n\n')

    w('struct PbUnicodeString { uint32_t ch; const char *str; };\n\n')
    for name, table in (('special_lower', sp_lower), ('special_upper', sp_upper)):
        items = sorted(table.items())
        w('static const struct PbUnicodeString pb_%s[%d] = {\n' % (name, len(items)))
        for k, v in items:
            w('  {0x%04X, %s},\n' % (k, c_string(v)))
        w('};\n\n')
    w('static const struct PbUnicodeString pb_casefold[%d] = {\n' % len(fold))
    for k, v in fold:
        w('  {0x%04X, %s},\n' % (k, c_string(v)))
    w('};\n')

    with open(out_path, 'w', encoding='utf-8') as f:
        f.write(''.join(o))
    return 0


sys.exit(main())

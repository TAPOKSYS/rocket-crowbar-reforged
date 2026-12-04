#!/usr/bin/env python3
"""Puts the resources of the weapon folders (rcr/<weapon>/res) into a mod directory:
res/ mirrors the mod (models, sound, sprites), res/hud.part.txt holds lines of sprites/hud.txt.

  res.py <mod dir> [weapon ...]            copy the files, merge the hud.txt lines
  res.py --check <mod dir> [weapon ...]    only report what differs, write nothing

A file that two weapons load sits in both folders; the copies must be equal.
"""
import pathlib, sys

def merge_hud(text, parts):
    eol = '\r\n' if '\r\n' in text else '\n'
    lines = text.split(eol)
    ic = next(i for i, l in enumerate(lines) if l.strip() and not l.startswith('//'))
    count = int(lines[ic])
    where = {tuple(l.split()[:2]): i for i, l in enumerate(lines) if len(l.split()) >= 7}
    for line in parts:
        key = tuple(line.split()[:2])
        if key in where:
            lines[where[key]] = line
        else:
            while lines and not lines[-1]:
                lines.pop()
            where[key] = len(lines)
            lines += [line, '']
            count += 1
    lines[ic] = str(count)
    return eol.join(lines)

def main(argv):
    check = '--check' in argv
    argv = [a for a in argv if a != '--check']
    if not argv:
        sys.exit(__doc__)
    mod = pathlib.Path(argv[0])
    root = pathlib.Path(__file__).resolve().parent.parent
    weapons = argv[1:] or sorted(p.parent.name for p in root.glob('*/res'))
    hud = mod / 'sprites' / 'hud.txt'
    old = hud.read_bytes().decode('latin-1')
    owners = {}
    for res in sorted(root.glob('*/res')):
        for f in sorted(res.rglob('*')):
            if f.is_file() and f.name != 'hud.part.txt':
                owners.setdefault(f.relative_to(res), []).append(f)
    for rel, copies in owners.items():
        if len({f.read_bytes() for f in copies}) > 1:
            sys.exit('the copies of %s differ: %s' % (rel, ' '.join(str(f) for f in copies)))
    files, parts = {}, []
    for w in weapons:
        res = root / w / 'res'
        if not res.is_dir():
            sys.exit('no res folder: %s' % res)
        for rel, copies in owners.items():
            if res / rel in copies:
                files[rel] = (res / rel, mod / rel)
        part = res / 'hud.part.txt'
        if part.exists():
            parts += [l for l in part.read_text('latin-1').splitlines() if l.strip() and not l.startswith('//')]
    files = list(files.values())
    changed = [(s, d) for s, d in files if not d.exists() or d.read_bytes() != s.read_bytes()]
    new = merge_hud(old, parts)
    for s, d in changed:
        print('differs:', d.relative_to(mod))
        if not check:
            d.parent.mkdir(parents=True, exist_ok=True)
            d.write_bytes(s.read_bytes())
    if new != old:
        print('differs: sprites/hud.txt')
        if not check:
            hud.write_bytes(new.encode('latin-1'))
    print('%s: %d files, %d hud lines, %s' % (' '.join(weapons), len(files), len(parts),
          'no differences' if not changed and new == old else ('differences found' if check else 'written')))

main(sys.argv[1:])

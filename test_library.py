"""Offline library fixtures. These model the index rules without running UIKit."""
from collections import Counter
from pathlib import Path
from tempfile import TemporaryDirectory
from unittest import TestCase, main
import json
import unicodedata
import zipfile

ROOT = Path(__file__).resolve().parent
CATALOG = json.loads((ROOT / 'catalog.json').read_bytes())

def files(row):
    return [row[k] for k in ('S', 'C', 'P')] + list(filter(None, row['M'].split(';')))

def key(name):
    return unicodedata.normalize('NFC', name.replace('\\', '/')).lower()

def selected_rows(rows, native, ids):
    # Match both ID and audio path, checking the unfiltered library.
    index = {r['B'].lower(): r for r in rows}
    counts = Counter(r['B'].lower() for r in rows)
    visible = Counter(r['B'].lower() for r in native)
    return [index[k] for r in native if (k := r['B'].lower()) in ids
            and k and counts[k] == visible[k] == 1 and index[k]['S'] == r['S']]

def scan(rows, present):
    reserved, added = set(), []
    for row in rows:
        names = files(row)
        reserved.update(names)
        if set(names[3:]) <= present:
            added.append(row)
    loose = {name for name in present - reserved if name.endswith(('.xml', '.xml.rnx'))}
    return added, loose

class Library(TestCase):
    def test_shared_soundtrack(self):
        a = dict(B='a', S='music.mp3', M='first.xml;', I='first notes')
        b = dict(B='b', S='music.mp3', M='second.xml;', I='second notes')
        rows = [a, b]
        for selection, expected in [({'a'},[a]),({'b'},[b]),({'a','b'},[a,b])]:
            self.assertEqual(selected_rows(rows[::-1], rows, selection), expected)
        self.assertEqual(selected_rows(rows + [a], [a], {'a'}), [])
        self.assertEqual(selected_rows(rows, [a,a], {'a'}), [])
        self.assertEqual(selected_rows(rows, [dict(a,S='other.mp3')], {'a'}), [])

    def test_incomplete_index(self):
        row = next(r for r in CATALOG['songs'] if 'GOODRAGE(Citric)' in r['M'])
        paths = set(files(row))
        missing = 'GOODRAGE(Citric)/GOODRAGE_GIGA.xml.rnx'
        loose = {'GOODRAGE(Citric)/independent.xml'}
        self.assertIn(missing, paths)
        self.assertEqual(scan([row], (paths - {missing}) | loose), ([],loose))
        self.assertEqual(scan([row], paths | loose), ([row],loose))

    def test_catalog_paths(self):
        rows = CATALOG['songs']
        self.assertEqual(len({r['B'].lower() for r in rows}), 1510)
        self.assertEqual(sum(len(files(r))-3 for r in rows), 2136)
        paths = set(p for r in rows for p in files(r))
        self.assertEqual(paths, set(CATALOG['files']))
        self.assertEqual(len({key(p) for p in paths}), 6666)
        special = [r for r in rows if r['S'].startswith(' ') or '/.' in r['S']]
        self.assertEqual(len(special), 2)
        # ZIP placeholder entries exercise metadata only. No game files used.
        with TemporaryDirectory() as tmp:
            path = Path(tmp) / 'pack.zip'
            with zipfile.ZipFile(path, 'w') as z:
                for r in special:
                    for p in files(r):
                        z.writestr(p, b'test')
                z.writestr('__rena_index_2', ''.join('S?'+r['S']+'\r\n' for r in special))
            with zipfile.ZipFile(path) as z:
                keys = {key(n) for n in z.namelist()}
                for line in z.read('__rena_index_2').decode().splitlines():
                    self.assertIn(key(line[2:]), keys)
                self.assertIn('(whitestars)/.mp3.rnx', keys)
                self.assertIn('(whitestars)/.jpg.rnx', keys)

    def test_move_batches(self):
        # Interruption at a batch boundary or index conflict must preserve old data.
        for stop in (0, 16, 32, 1510, None):
            old={'existing'}; installed=set(old); moved={}; committed=False
            for i in range(1510):
                if stop==i: break
                name=f'Lab-{i}'
                installed.add(name)
                moved[name]=i
            if stop is None: committed=True
            if not committed: installed.difference_update(moved)
            self.assertEqual(len(installed), 1511 if committed else 1)
            self.assertTrue(old.issubset(installed))

if __name__ == '__main__':
    main()

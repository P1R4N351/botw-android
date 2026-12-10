"""The shrines on both second screens' maps (owner, 2026-12-10: "both totk and botw second screen maps should show
discovered shrines and their state").

- games/totk/tests/companion/test_totk_shrines.c runs the Tears of the Kingdom reader's C (totk_shrines.c, TotK
  Native's BYML reader totk_byml.c, totk_gamedata.c's shrine states) against a location table written here in the
  shape of the 1.4.3 Banc/MainField/LocationArea/MainField.locationarea (no game file) and a fake GameDataMgr.
- The packages: Tears of the Kingdom's shrine markers are Breath of the Wild's (same sizes, opacities and tint binds),
  bound to the module's names; both Map pages open the same card (name, state, Cancel) for a tapped shrine.
"""
import json
import shutil
import subprocess
import tempfile
import unittest
from pathlib import Path

from tests.test_companion_quests import byml

ROOT = Path(__file__).resolve().parents[1]
TOTK = ROOT / 'games/totk'
VENDOR = TOTK / 'duo/vendor/companions'
READER = VENDOR / 'native/modules/totk_reader'
BOTW = VENDOR / 'packages/BreathOfTheWild/dualscreen/manifest.json'
TOTK_PKG = VENDOR / 'packages/TearsOfTheKingdom/dualscreen/manifest.json'


def location(name):
    return f'Work/Location/{name}.game__location__Location.gyml'


TABLE = {
    'Shrine': [
        {'LocationName': location('Dungeon000'), 'Trans': [[343.5, 135.25, 1009.0]], 'InstanceID': ['1']},
        {'LocationName': location('Dungeon005'), 'Trans': [[4346.0, 284.0, -2876.0]], 'InstanceID': ['2']},
        {'LocationName': location('Dungeon151'), 'Trans': [[-4000.0, 100.0, 2000.0]], 'InstanceID': ['3']},
        {'LocationName': location('Dungeon152'), 'Trans': [[0.0, 0.0, 0.0]]},           # past the flags: refused
        {'LocationName': location('Dungeon007'), 'Trans': []},                          # no position
        {'LocationName': location('Dungeon009'), 'Trans': [[9000.0, 0.0, 0.0]]},        # off the map
        {'LocationName': 'Work/Location/Dungeon.game__location__Location.gyml', 'Trans': [[1.0, 2.0, 3.0]]},
    ],
    'CheckPoint': [{'LocationName': location('CheckPoint001'), 'Trans': [[1.0, 2.0, 3.0]]}],
}


def page(m, pid):
    return next(p for p in m['pages'] if p['id'] == pid)['widgets']


class ShrineReader(unittest.TestCase):
    def test_reader_against_a_made_up_table(self):
        cc = shutil.which('cc') or shutil.which('gcc') or shutil.which('clang')
        if not cc:
            self.skipTest('no C compiler')
        with tempfile.TemporaryDirectory() as temp:
            temp = Path(temp)
            (temp / 'locationarea.byml').write_bytes(byml(TABLE))
            exe = temp / 'test_totk_shrines'
            built = subprocess.run([cc, '-std=c11', '-D_GNU_SOURCE', '-Wall', '-Wextra', '-Werror', '-I', str(READER),
                                    str(TOTK / 'tests/companion/test_totk_shrines.c'), str(READER / 'totk_shrines.c'),
                                    str(READER / 'totk_byml.c'), str(READER / 'totk_gamedata.c'),
                                    str(READER / 'companion_snapshot.c'), str(READER / 'totk_reader_ro.c'),
                                    '-lm', '-lpthread', '-o', str(exe)], capture_output=True, text=True, timeout=300)
            self.assertEqual(built.returncode, 0, built.stdout + built.stderr)
            run = subprocess.run([str(exe), str(temp / 'locationarea.byml')], capture_output=True, text=True, timeout=60)
            self.assertEqual(run.returncode, 0, run.stdout + run.stderr)
            self.assertIn('pass: shrine table and states', run.stdout)

    def test_tower_and_lightroot_tables(self):
        cc = shutil.which('cc') or shutil.which('clang')
        if not cc:
            self.skipTest('no C compiler')
        def row(name, x, y, z):
            return {'LocationName': location(name), 'Trans': [[x, y, z]]}
        main = {'Tower': [row('Tower01', 1.0, 2.0, 3.0), row('Tower15', 4.0, 5.0, 6.0),
                          row('Tower16', 0.0, 0.0, 0.0), row('Tower02', 9000.0, 0.0, 0.0)],
                'Dungeon': [row('LargeDungeonThunder', 7.0, 8.0, 9.0)]}
        depths = {'CheckPoint': [row('CheckPoint000', 3.0, -4.0, -7.0), row('CheckPoint119', 5.0, -6.0, 7.0), row('CheckPoint147', 8.0, -9.0, 10.0),
                                  row('CheckPoint152', 0.0, 0.0, 0.0)],
                  'Dungeon': [row('LargeDungeonFire', 2.0, -3.0, 4.0)]}
        with tempfile.TemporaryDirectory() as temp:
            temp = Path(temp)
            (temp / 'main').write_bytes(byml(main)); (temp / 'depths').write_bytes(byml(depths))
            exe = temp / 'landmarks'
            cmd = [cc, '-std=c11', '-Wall', '-Wextra', '-Werror', '-I', str(READER),
                   str(TOTK / 'tests/companion/test_totk_landmarks.c'), str(READER / 'totk_landmarks.c'),
                   str(READER / 'totk_byml.c'), '-lm', '-o', str(exe)]
            built = subprocess.run(cmd, capture_output=True, text=True, timeout=60)
            self.assertEqual(built.returncode, 0, built.stdout + built.stderr)
            run = subprocess.run([str(exe), str(temp / 'main'), str(temp / 'depths')], capture_output=True, text=True, timeout=60)
            self.assertEqual(run.returncode, 0, run.stdout + run.stderr)
            self.assertIn('pass: tower and lightroot locations', run.stdout)

    def test_no_shrine_data_is_shipped(self):
        # names, positions and layers come from the player's romfs at runtime
        for name in ('totk_shrines.c', 'totk_shrines.h', 'totk_gamedata.c', '../0100F2C0115B6000.cpp'):
            text = (READER / name).read_text()
            for word in ('Tajikats', 'Jochi-iu', 'Sitsum', '343.85', '4346.6'):
                self.assertNotIn(word, text, name)
        self.assertNotIn('GPL', (READER / 'totk_shrines.c').read_text())
        build = (TOTK / 'duo/CMakeLists.txt').read_text()
        self.assertIn('${MODULES}/totk_reader/totk_shrines.c', build)


class ShrinePages(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.botw = json.loads(BOTW.read_text())
        cls.totk = json.loads(TOTK_PKG.read_text())

    def landmarks(self, m, area):
        return [d for d in m['map']['areas'][area]['dynamic_markers'] if d['group'] == 'native_landmarks']

    def test_markers_are_breath_of_the_wild_s(self):
        for botw_area, totk_area, prefix in (('ReadyHyrule', 'TotkMini', 'totk.map.ready.poi.{i}.'),
                                             ('FullHyrule', 'TotkFull', 'totk.map.poi.{i}.')):
            ours = self.landmarks(self.totk, totk_area)
            theirs = [d for d in self.landmarks(self.botw, botw_area) if 'kind_shrine' in d['kind']]
            self.assertEqual(len(ours), 3, totk_area)   # halo, frame, core
            self.assertEqual(len(theirs), 3, botw_area)
            for a, b in zip(ours, theirs):
                for k in ('size', 'opacity', 'hide_when_kind'):
                    self.assertEqual(a[k], b[k], (totk_area, k))
                self.assertEqual(a['icon_src_bind'].rsplit('.', 1)[1], b['icon_src_bind'].rsplit('.', 1)[1])
                self.assertEqual(a['tint_bind'].rsplit('.', 1)[1], b['tint_bind'].rsplit('.', 1)[1])
                self.assertTrue(a['kind'].startswith(prefix) and a['kind'].endswith('.kind_shrine'), a['kind'])
                self.assertEqual(a['show_bind'], 'totk.map.poi.valid')
            self.assertEqual(ours[0]['count'], 24 if totk_area == 'TotkMini' else 325)
        tap = next(w for w in page(self.totk, 'map') if w.get('type') == 'map')
        self.assertEqual(tap['marker_tap_groups'], ['native_landmarks'])
        self.assertEqual(self.totk['actions'][tap['on_marker_tap']],
                         {'kind': 'module', 'action': 'totk.shrine', 'argument': '$payload'})

    def test_player_marks_use_snapshot_values(self):
        for area, count, prefix in (('TotkMini', 32, 'totk.map.ready.marks.'), ('TotkFull', 306, 'totk.map.marks.')):
            marks = [d for d in self.totk['map']['areas'][area]['dynamic_markers'] if d.get('group') == 'player_marks']
            self.assertEqual(len(marks), 1)
            self.assertEqual(marks[0]['count'], count)
            for key in ('x', 'y', 'kind'):
                self.assertEqual(marks[0][key], prefix + '{i}.' + key)
            self.assertEqual(marks[0]['icon_src_bind'], prefix + '{i}.icon')
            self.assertEqual(marks[0]['tint_bind'], prefix + '{i}.tint')

    def test_both_cards_show_name_and_state(self):
        def card(widgets, gate):
            return {w['id']: w for w in widgets if w.get('id', '').startswith(('full_map_20', 'pg_map_edge_inspect',
                    'up_map_direct_cancel')) and w.get('need_bind') == gate}
        botw = card(page(self.botw, 'map'), 'pp_map_inspect')
        botw.update(card(page(self.botw, 'map'), 'botw.map.ui.inspect'))
        totk = card(page(self.totk, 'map'), 'totk.map.inspect')
        for wid in ('full_map_203', 'full_map_205', 'full_map_206', 'pg_map_edge_inspect', 'up_map_direct_cancel_fill',
                    'up_map_direct_cancel_label', 'up_map_direct_cancel_tap'):
            self.assertIn(wid, botw)
            self.assertIn(wid, totk)
            self.assertEqual(botw[wid]['rect'], totk[wid]['rect'], wid)
        # the state line (TotK Native's local change to Breath of the Wild's package, vendor README "Local changes")
        self.assertEqual(botw['full_map_206']['bind_text'], 'botw.map.ui.inspect.status')
        self.assertEqual(totk['full_map_206']['bind_text'], 'totk.map.inspect.status')
        for k in ('text_scale', 'color', 'wrap_width', 'max_lines'):
            self.assertEqual(botw['full_map_206'][k], totk['full_map_206'][k], k)
        self.assertEqual(totk['full_map_205']['bind_text'], 'totk.map.inspect.name')
        self.assertEqual(totk['up_map_direct_cancel_label']['text'], 'Cancel')
        self.assertEqual(self.totk['actions'][totk['up_map_direct_cancel_tap']['on_tap']]['action'], 'totk.shrine_close')
        local = (TOTK / 'duo/vendor/README.md').read_text()
        self.assertIn('full_map_206', local[local.index('## Local changes'):])


if __name__ == '__main__':
    unittest.main()

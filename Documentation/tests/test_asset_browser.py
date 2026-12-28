"""Offline checks with synthetic source trees. Never invoke the external checkout."""
import sys
import unittest
from pathlib import Path
from tempfile import TemporaryDirectory
from unittest.mock import patch

with patch.object(sys, 'path', [str(Path(__file__).resolve().parents[1] / 'tools'), *sys.path]):
    import asset_browser as browser


class Lookup(unittest.TestCase):
    def setUp(self):
        temp = TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        root = Path(temp.name)
        self.clone = root / 'Others/anno-asset-browser'
        self.doc = root / 'Documentation'
        paths = patch.multiple(browser, CLONE=self.clone, DOC=self.doc, REPOSITORY=root,
                               RDA=self.clone / 'app/anno_rda_extract.py')
        paths.start()
        self.addCleanup(paths.stop)

    def put(self, path, text):
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(text, encoding='utf-8')

    def test_scopes_and_fresh_lines(self):
        self.put(self.doc / 'reference/notes.md', 'a.b')
        self.assertEqual(len(browser.search('native', 'a.b', 1)), 1)
        self.assertEqual(browser.search('maps', 'a.b', 1), [])
        base = self.clone / 'docs/anno1800/engine'
        for part in ('runtime', 'names', 'rendering'):
            self.put(base / part / 'test.md', '# Title\naxb\nA.B')
        self.assertEqual(len(browser.search('names', 'a.b', 4)), 1)
        hits = browser.search('maps', 'a.b', 4)
        self.assertEqual(len(hits), 1)
        self.assertEqual(hits[0][-3], 3)
        self.put(base / 'runtime/test.md', 'removed')
        self.assertEqual(browser.search('maps', 'a.b', 4), [])

    def test_commit_and_packed_branch(self):
        git = self.clone / '.git'
        self.put(git / 'HEAD', 'ref: refs/heads/main\n')
        self.put(git / 'packed-refs', 'a' * 40 + ' refs/heads/main\n')
        self.assertEqual(browser.revision(), 'a' * 40)
        self.put(git / 'refs/heads/main', 'b' * 40)
        self.assertEqual(browser.revision(), 'b' * 40)

    def test_research_origin_and_range(self):
        binary = self.doc / 'anno_research.exe'
        self.put(binary, '')
        self.put(binary.with_suffix('.revision'), 'a' * 40)
        self.put(self.clone / '.git/HEAD', 'a' * 40)
        with patch.object(browser, 'RESEARCH', binary), \
                patch.object(browser, 'image', side_effect=lambda name: name + '.exe'), \
                patch.object(browser.subprocess, 'run') as run:
            run.return_value.returncode = 0
            with patch.object(sys, 'argv', ['lookup', '--profile', 'steam', '--research', 'twin', '0x140d5ca40']):
                self.assertEqual(browser.main(), 0)
                self.assertEqual(run.call_args.args[0][-4:], ['--exe', 'steam.exe', '--other', 'ubisoft.exe'])
            with patch.object(sys, 'argv', ['lookup', '--research', 'writers', '0x1c', '--span', '0x20', '0x40']):
                self.assertEqual(browser.main(), 0)
                self.assertEqual(run.call_args.args[0][-3:], ['--in', '0x20', '0x40'])
                self.put(self.clone / '.git/HEAD', 'b' * 40)
                with self.assertRaisesRegex(SystemExit, 'outdated'):
                    browser.main()
                self.assertEqual(run.call_count, 2)

    def test_unknown_image(self):
        self.put(self.doc.parent / 'NativeModBase/profiles.h', '{"steam-34201", "' + 'a' * 64 + '"}')
        image = self.doc / 'test.exe'
        self.put(image, 'different image')
        with patch.object(browser, 'configured_path', return_value=image):
            with self.assertRaisesRegex(SystemExit, 'Unknown steam'):
                browser.image('steam')

    def test_benchmark_requires_every_pair_at_rank_one(self):
        pairs = '0x10\t0x30\n0x20\t0x40\n'
        good = '0x10 0x30: 1 of 3 (Marks)\n0x20 0x40: 1 of 4 (Place(1))\n'
        self.assertTrue(browser.benchmark_passed(good, pairs))
        for bad in ('', good.splitlines()[0], good.replace('1 of 4', '2 of 4'),
                    good.replace('0x40', '0x30'), '2 known twins: 2 found first'):
            self.assertFalse(browser.benchmark_passed(bad, pairs))

    def test_archive_arguments(self):
        self.put(browser.RDA, '')
        for action in (['--order'], ['--stat', 'data/test.xml']):
            with patch.object(sys, 'argv', ['lookup', *action]), \
                    patch.object(browser, 'configured_path', return_value='Game Folder'), \
                    patch.object(browser.subprocess, 'run') as run:
                run.return_value.returncode = 0
                self.assertEqual(browser.main(), 0)
                command = run.call_args.args[0]
                self.assertEqual(command[command.index(str(browser.RDA)) + 1:],
                                 [action[0][2:], *action[1:], '--game', '1800',
                                  '--game-dir', 'Game Folder', '--json'])


if __name__ == '__main__':
    unittest.main()

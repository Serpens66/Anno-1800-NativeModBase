"""Native tools resolve their own repository and historical inputs independently."""
import importlib.util
import json
import os
from pathlib import Path
import shutil
import tempfile
import unittest
from unittest.mock import patch


TOOL = Path(__file__).resolve().parents[1] / 'tools/workspace_paths.py'


class WorkspacePaths(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.repo = Path(self.temp.name) / 'Native'
        self.doc = self.repo / 'Documentation'
        (self.doc / 'tools').mkdir(parents=True)
        shutil.copyfile(TOOL, self.doc / 'tools/workspace_paths.py')
        (self.doc / 'local.json').write_text(json.dumps({
            'configVersion': 1, 'outputPath': 'out', 'sources': {},
            'nativeReferences': {'steamExe': 'out/retained/Anno1800.exe'},
            'pathAliases': {'Z:/old/SharedMods/Documentation': '.'}}), encoding='utf-8')
        with patch.dict(os.environ, {}, clear=False):
            os.environ.pop('ANNO_DOCUMENTATION_CONFIG', None)
            spec = importlib.util.spec_from_file_location('native_test_paths', self.doc / 'tools/workspace_paths.py')
            self.paths = importlib.util.module_from_spec(spec)
            spec.loader.exec_module(self.paths)

    def test_native_is_the_only_default_repository(self):
        self.assertEqual(self.paths.source_roots(), {'Native': self.repo})
        self.assertEqual(self.paths.source_relative(self.doc / 'README.md'), Path('Native/Documentation/README.md'))
        self.assertEqual(self.paths.output_path('checks'), self.doc / 'out/checks')

    def test_historical_identities_do_not_require_sharedmods(self):
        for value in ('SharedMods/Documentation/reverse-engineering/README.md',
                      'Native/Documentation/reverse-engineering/README.md',
                      'Documentation/reverse-engineering/README.md',
                      'workspace:SharedMods/Documentation/reverse-engineering/README.md',
                      'Z:/old/SharedMods/Documentation/reverse-engineering/README.md'):
            with self.subTest(value=value):
                self.assertEqual(self.paths.source_path(value), self.doc / 'reverse-engineering/README.md')
        for name in ('NativeModBase', 'NativeFixes'):
            self.assertEqual(self.paths.source_path('SharedMods/' + name + '/README.md'), self.repo / name / 'README.md')

    def test_new_identities_are_native_and_outputs_cannot_escape(self):
        self.assertEqual(self.paths.current_source_id('workspace:SharedMods/NativeModBase/api.h'),
                         'workspace:Native/NativeModBase/api.h')
        self.assertEqual(self.paths.current_source_id('workspace:Documentation/reverse-engineering/README.md'),
                         'workspace:Native/Documentation/reverse-engineering/README.md')
        self.assertEqual(self.paths.configured_path('nativeReferences.steamExe', required=False), self.doc / 'out/retained/Anno1800.exe')
        with self.assertRaises(self.paths.ConfigurationError):
            self.paths.output_path('../outside')


if __name__ == '__main__':
    unittest.main()

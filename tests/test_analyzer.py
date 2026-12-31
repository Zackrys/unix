#!/usr/bin/env python3
"""Independent expected values and process identity checks. Standard library only."""
import json
import os
import random
import subprocess
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
PROGRAM = ROOT / 'build' / 'unix-analyzer'
MODES = ('serial', 'thread', 'process')
SEPARATORS = b' \t\n\r\v\f'


def reference(data):
    return {'lines': data.count(b'\n'), 'words': len(data.split()), 'bytes': len(data)}


class AnalyzerTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.folder = Path(self.temp.name)

    def tearDown(self):
        self.temp.cleanup()

    def write(self, name, data):
        p = self.folder / name
        p.write_bytes(data)
        return p

    def run_mode(self, mode, paths, code=0):
        result = subprocess.run([str(PROGRAM), '--mode', mode, '--json', '--', *map(str, paths)],
                                capture_output=True, text=True, timeout=10)
        self.assertEqual(result.returncode, code, result.stderr + result.stdout)
        return json.loads(result.stdout)

    def check_data(self, data):
        p = self.write('input.txt', data)
        for mode in MODES:
            with self.subTest(mode=mode):
                obj = self.run_mode(mode, [p])
                for key, value in reference(data).items():
                    self.assertEqual(obj['files'][0][key], value)
                    self.assertEqual(obj['total'][key], value)

    def test_empty(self):
        self.check_data(b'')

    def test_no_final_newline(self):
        self.check_data(b'one two')

    def test_all_ascii_whitespace(self):
        self.check_data(b' \t\n\r\v\fword\tend\r\n')

    def test_cross_read_buffer(self):
        self.check_data(b'x' * 20000 + b' ' + b'y' * 10000 + b'\n')

    def test_utf8_bytes_not_characters(self):
        self.check_data('你好 UNIX\n多线程 多进程\n'.encode())

    def test_binary_nul(self):
        self.check_data(b'a\x00b c\n\x00')

    def test_crlf(self):
        self.check_data(b'alpha beta\r\ngamma\r\n')

    def test_random_bytes(self):
        generator = random.Random(20261230)
        self.check_data(bytes(generator.randrange(256) for _ in range(16000)))

    def test_three_files_and_worker_pids(self):
        paths = [ROOT / 'samples' / n for n in ('alpha.txt', 'beta.txt', 'notes.txt')]
        for mode in MODES:
            obj = self.run_mode(mode, paths)
            self.assertEqual(obj['total'], {'successful_files': 3, 'lines': 5, 'words': 16, 'bytes': 117})
            pids = [r['pid'] for r in obj['files']]
            if mode == 'process':
                self.assertEqual(len(set(pids)), 3)
                self.assertNotIn(obj['parent_pid'], pids)
            else:
                self.assertEqual(set(pids), {obj['parent_pid']})

    def test_spaces_quotes_control_and_chinese_path(self):
        for name in ('two words.txt', 'quote"file.txt', 'line\nbreak.txt', '中文.txt'):
            p = self.write(name, b'test\n')
            for mode in MODES:
                obj = self.run_mode(mode, [p])
                self.assertEqual(obj['files'][0]['path'], str(p))

    def test_partial_failure_keeps_good_results(self):
        good = self.write('good.txt', b'ok\n')
        for mode in MODES:
            obj = self.run_mode(mode, [good, self.folder / 'missing.txt'], 1)
            self.assertTrue(obj['files'][0]['ok'])
            self.assertFalse(obj['files'][1]['ok'])
            self.assertEqual(obj['total']['successful_files'], 1)
            self.assertEqual(obj['total']['bytes'], 3)

    def test_directory_rejected(self):
        for mode in MODES:
            obj = self.run_mode(mode, [self.folder], 1)
            self.assertFalse(obj['files'][0]['ok'])

    def test_fifo_rejected_without_blocking(self):
        fifo = self.folder / 'fifo'
        os.mkfifo(fifo)
        for mode in MODES:
            self.assertFalse(self.run_mode(mode, [fifo], 1)['files'][0]['ok'])

    def test_limit_32_files(self):
        p = self.write('file', b'x\n')
        for mode in MODES:
            obj = self.run_mode(mode, [p] * 32)
            self.assertEqual(obj['total']['successful_files'], 32)
            self.assertEqual(obj['total']['words'], 32)
            if mode == 'process':
                self.assertEqual(len({f['pid'] for f in obj['files']}), 32)

    def test_bad_mode(self):
        result = subprocess.run([str(PROGRAM), '--mode', 'bad', 'file'], capture_output=True)
        self.assertEqual(result.returncode, 2)

    def test_no_files(self):
        self.assertEqual(subprocess.run([str(PROGRAM)], capture_output=True).returncode, 2)

    def test_too_many_files(self):
        self.assertEqual(subprocess.run([str(PROGRAM), '--', *(['file'] * 33)], capture_output=True).returncode, 2)

    def test_unknown_option(self):
        self.assertEqual(subprocess.run([str(PROGRAM), '--oops'], capture_output=True).returncode, 2)

    def test_help_and_default_mode(self):
        self.assertEqual(subprocess.run([str(PROGRAM), '--help'], capture_output=True).returncode, 0)
        p = self.write('data', b'ok')
        result = subprocess.run([str(PROGRAM), '--json', '--', str(p)], capture_output=True, text=True)
        self.assertEqual(json.loads(result.stdout)['mode'], 'serial')

    def test_against_wc_in_c_locale(self):
        p = self.write('compare.txt', b'alpha beta\r\n\tword\nend')
        env = dict(os.environ, LC_ALL='C')
        output = subprocess.check_output(['wc', '-l', '-w', '-c', str(p)], env=env, text=True)
        expected = list(map(int, output.split()[:3]))
        for mode in MODES:
            row = self.run_mode(mode, [p])['files'][0]
            self.assertEqual([row['lines'], row['words'], row['bytes']], expected)


if __name__ == '__main__':
    unittest.main(verbosity=2)

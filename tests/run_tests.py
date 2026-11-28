"""Host tests: python tests/run_tests.py [--compiler /path/to/g++]."""
import argparse
import datetime
import os
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]


class TimezoneTests(unittest.TestCase):
    def test_firmware_posix_timezone(self):
        # Use the same newlib/POSIX TZ rule as the device, in a POSIX subprocess.
        # On Windows use MSYS2's Python if available; otherwise mark this test skipped.
        if not hasattr(__import__('time'), 'tzset'):
            self.skipTest('Host C runtime has no POSIX tzset; checked separately with MSYS2 date')
        import time
        previous = os.environ.get('TZ')
        try:
            os.environ['TZ'] = 'CET-1CEST,M3.5.0,M10.5.0/3'
            time.tzset()
            for month, expected in [(1, 13), (7, 14)]:
                epoch = datetime.datetime(2026, month, 15, 12, tzinfo=datetime.timezone.utc).timestamp()
                self.assertEqual(time.localtime(epoch).tm_hour, expected)
        finally:
            if previous is None:
                os.environ.pop('TZ', None)
            else:
                os.environ['TZ'] = previous
            time.tzset()


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--compiler')
    args = parser.parse_args()
    compiler = args.compiler or shutil.which('g++') or 'C:/msys64/ucrt64/bin/g++.exe'
    env = os.environ.copy()
    env['PATH'] = str(Path(compiler).resolve().parent) + os.pathsep + env.get('PATH', '')
    with tempfile.TemporaryDirectory(prefix='gauge-tests-') as tmp:
        executable = Path(tmp) / 'test_logic.exe'
        subprocess.run([compiler, '-std=c++17', '-Wall', '-Wextra', '-Werror',
                        '-I', str(ROOT / 'src'),
                        '-DGAUGE_CONFIG_HEADER="config.example.h"', '-I', str(ROOT),
                        str(ROOT / 'tests/test_logic.cpp'), '-o', str(executable)], check=True, env=env)
        subprocess.run([str(executable)], check=True, env=env)
        pwm_test = Path(tmp) / 'test_pwm.exe'
        subprocess.run([compiler, '-std=c++17', '-Wall', '-Wextra', '-Werror',
                        '-I', str(ROOT / 'tests/fakes'), '-I', str(ROOT / 'src'),
                        str(ROOT / 'tests/test_pwm.cpp'), str(ROOT / 'src/esp_pwm.cpp'),
                        '-o', str(pwm_test)], check=True, env=env)
        subprocess.run([str(pwm_test)], check=True, env=env)
        portal_test = Path(tmp) / 'test_portal.exe'
        subprocess.run([compiler, '-std=c++17', '-Wall', '-Wextra', '-Werror',
                        '-I', str(ROOT / 'src'), str(ROOT / 'tests/test_portal.cpp'),
                        '-o', str(portal_test)], check=True, env=env)
        subprocess.run([str(portal_test)], check=True, env=env)
    date = Path('C:/msys64/usr/bin/date.exe')
    if date.exists():
        tz_env = dict(env, TZ='CET-1CEST,M3.5.0,M10.5.0/3')
        for day, expected in [('2026-01-15 12:00 UTC', '13'), ('2026-07-15 12:00 UTC', '14')]:
            actual = subprocess.check_output([str(date), '-d', day, '+%H'], env=tz_env, text=True).strip()
            assert actual == expected, (day, actual)
        print('PASS: POSIX timezone winter UTC+1 / summer UTC+2 (MSYS2).')
    suite = unittest.defaultTestLoader.loadTestsFromTestCase(TimezoneTests)
    if not unittest.TextTestRunner().run(suite).wasSuccessful():
        raise SystemExit(1)


if __name__ == '__main__':
    main()

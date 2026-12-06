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


def pin_tests(compiler, env, tmp):
    config = Path(tmp) / 'pin-config.h'
    probe = Path(tmp) / 'pin_probe.cpp'
    probe.write_text('#include "settings.h"\n'
                     'static_assert(settings::hoursPin == EXPECT_H);\n'
                     'static_assert(settings::minutesPin == EXPECT_M);\n'
                     'int main() {}\n', encoding='utf-8')
    common = [compiler, '-std=c++17', '-Wall', '-Wextra', '-Werror',
              '-I', str(tmp), '-I', str(ROOT / 'src'),
              '-DGAUGE_CONFIG_HEADER="pin-config.h"']
    cases = [('', 26, 27), ('#define GAUGE_HOURS_PIN 25\n', 25, 27),
             ('#define GAUGE_MINUTES_PIN 33\n', 26, 33),
             ('#define GAUGE_HOURS_PIN 25\n#define GAUGE_MINUTES_PIN 26\n', 25, 26),
             ('#define GAUGE_HOURS_PIN 27\n#define GAUGE_MINUTES_PIN 26\n', 27, 26)]
    for definitions, hours, minutes in cases:
        config.write_text(definitions, encoding='utf-8')
        subprocess.run(common + [f'-DEXPECT_H={hours}', f'-DEXPECT_M={minutes}',
                                '-c', str(probe), '-o', str(Path(tmp) / 'probe.o')], check=True, env=env)
        if (hours, minutes) in [(26, 27), (25, 26), (27, 26)]:
            executable = Path(tmp) / f'test_pwm_{hours}_{minutes}.exe'
            subprocess.run(common + ['-I', str(ROOT / 'tests/fakes'),
                           str(ROOT / 'tests/test_pwm.cpp'), str(ROOT / 'src/esp_pwm.cpp'),
                           '-o', str(executable)], check=True, env=env)
            subprocess.run([str(executable)], check=True, env=env)
    # Probe every excluded GPIO and each channel, including single-override collisions.
    allowed = {4, 13, 14, 16, 17, 18, 19, 21, 22, 23, 25, 26, 27, 32, 33}
    count = 0
    for macro, collision in [('GAUGE_HOURS_PIN', 27), ('GAUGE_MINUTES_PIN', 26)]:
        for value in [n for n in range(-1, 41) if n not in allowed] + [collision]:
            config.write_text(f'#define {macro} {value}\n', encoding='utf-8')
            result = subprocess.run(common + ['-DEXPECT_H=26', '-DEXPECT_M=27',
                                    '-c', str(probe), '-o', str(Path(tmp) / 'probe.o')],
                                    capture_output=True, text=True, env=env)
            expected = 'must be different' if value == collision else 'unsupported gauge output GPIO'
            if result.returncode == 0 or expected not in result.stderr:
                raise AssertionError(f'Negative GPIO probe failed: {macro}={value}\n{result.stderr}')
            count += 1
    print(f'PASS: 5 isolated pin configurations, 3 actual PWM adapter variants, {count} rejected GPIO configurations.')


def calibration_tests(compiler, env, tmp):
    config = Path(tmp) / 'calibration-config.h'
    probe = Path(tmp) / 'calibration_probe.cpp'
    probe.write_text('#include "settings.h"\n#include "gauge_logic.h"\n'
                     'static_assert(settings::hoursFullScalePercent == EXPECT_H);\n'
                     'static_assert(settings::minutesFullScalePercent == EXPECT_M);\n'
                     'int main() {}\n', encoding='utf-8')
    common = [compiler, '-std=c++17', '-Wall', '-Wextra', '-Werror',
              '-I', str(tmp), '-I', str(ROOT / 'src'),
              '-DGAUGE_CONFIG_HEADER="calibration-config.h"']
    cases = [('', '3.94', '3.94'),
             ('#define GAUGE_HOURS_FULL_SCALE_PERCENT 3.125f\n', '3.125', '3.94'),
             ('#define GAUGE_MINUTES_FULL_SCALE_PERCENT 2\n', '3.94', '2'),
             ('#define GAUGE_HOURS_FULL_SCALE_PERCENT 3.125\n'
              '#define GAUGE_MINUTES_FULL_SCALE_PERCENT 1.5625\n', '3.125', '1.5625')]
    for definitions, hours, minutes in cases:
        config.write_text(definitions, encoding='utf-8')
        subprocess.run(common + [f'-DEXPECT_H={hours}', f'-DEXPECT_M={minutes}',
                                '-c', str(probe), '-o', str(Path(tmp) / 'calibration.o')],
                       check=True, env=env)
    for macro in ['GAUGE_HOURS_FULL_SCALE', 'GAUGE_MINUTES_FULL_SCALE']:
        for extra in ['', '#define GAUGE_HOURS_FULL_SCALE_PERCENT 3.125\n'
                          '#define GAUGE_MINUTES_FULL_SCALE_PERCENT 1.5625\n']:
            config.write_text(f'#define {macro} 41550\n' + extra, encoding='utf-8')
            result = subprocess.run(common + ['-DEXPECT_H=3.94', '-DEXPECT_M=3.94',
                                    '-c', str(probe), '-o', str(Path(tmp) / 'calibration.o')],
                                    capture_output=True, text=True, env=env)
            assert result.returncode != 0 and 'Migrate GAUGE_*_FULL_SCALE' in result.stderr
    print('PASS: default/float/double/integer calibration configs and 4 legacy macro rejections.')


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
        pin_tests(compiler, env, tmp)
        calibration_tests(compiler, env, tmp)
        portal_test = Path(tmp) / 'test_portal.exe'
        subprocess.run([compiler, '-std=c++17', '-Wall', '-Wextra', '-Werror',
                        '-I', str(ROOT / 'src'), str(ROOT / 'tests/test_portal.cpp'),
                        '-o', str(portal_test)], check=True, env=env)
        subprocess.run([str(portal_test)], check=True, env=env)
        cli_test = Path(tmp) / 'test_cli.exe'
        subprocess.run([compiler, '-std=c++17', '-Wall', '-Wextra', '-Werror',
                        '-I', str(ROOT / 'src'), str(ROOT / 'tests/test_cli.cpp'),
                        '-o', str(cli_test)], check=True, env=env)
        subprocess.run([str(cli_test)], check=True, env=env)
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

"""Build isolated copies without reading/copying the user's local config.h.

Run: python tests/check_builds.py [--pio path/to/platformio]
"""
import argparse
import os
from pathlib import Path
import shutil
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--pio', default=str(Path.home() / '.platformio/penv/Scripts/platformio.exe'))
    args = parser.parse_args()
    with tempfile.TemporaryDirectory(prefix='gauge-builds-') as tmp:
        project = Path(tmp)
        shutil.copytree(ROOT / 'src', project / 'src')
        shutil.copyfile(ROOT / 'platformio.ini', project / 'platformio.ini')
        cases = [('without-config', None, 'esp32dev'),
                 ('legacy-pins', (25, 26), 'esp32dev'),
                 ('swapped-pins', (27, 26), 'experiment-offline'),
                 ('wifi-default-pins', (26, 27), 'experiment-wifi-idle'),
                 ('ramp-percent', (26, 27), 'experiment-ramp'),
                 ('ntp-percent', (26, 27), 'experiment-ntp')]
        for label, pins, environment in cases:
            configured = pins is not None
            if configured:
                # No real SSID/password is read, printed or copied.
                example = (ROOT / 'config.example.h').read_text(encoding='utf-8')
                example = example.replace('GAUGE_WIFI_SSID ""', 'GAUGE_WIFI_SSID "test-network-not-real"')
                example = example.replace('GAUGE_WIFI_PASSWORD ""', 'GAUGE_WIFI_PASSWORD "test-password-not-real"')
                example = example.replace('GAUGE_HOURS_PIN 26', f'GAUGE_HOURS_PIN {pins[0]}')
                example = example.replace('GAUGE_MINUTES_PIN 27', f'GAUGE_MINUTES_PIN {pins[1]}')
                (project / 'config.h').write_text(example, encoding='utf-8')
            result = subprocess.run([args.pio, 'run', '-d', str(project), '-e', environment],
                                    capture_output=True, text=True, errors='replace')
            for line in result.stdout.splitlines():
                if any(token in line for token in ['RAM:', 'Flash:', '[SUCCESS]', '[FAILED]']):
                    print(label + ': ' + line)
            if result.returncode:
                print(result.stdout)
                print(result.stderr)
                raise SystemExit(result.returncode)
            assert (project / f'.pio/build/{environment}/firmware.elf').exists()
    print('PASS: six isolated ESP32 builds; no local credentials read or modified; temporary images removed.')


if __name__ == '__main__':
    main()

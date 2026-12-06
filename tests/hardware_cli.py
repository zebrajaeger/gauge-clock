"""Explicitly authorized COM10 CLI test. No host network changes or secret output.

Reuses existing local build credentials in memory for the persistence test.
Does not read back the NVS secret; successful boot/reconnect verifies usability,
not whether the previous NVS credentials differed from the local build settings.
"""
import time
import serial
from hardware_portal import build_credentials


def main():
    ssid, password = build_credentials()
    if not ssid:
        raise RuntimeError('No local test-network credentials available')
    secrets = [password] if password else []
    with serial.Serial('COM10', 115200, timeout=0.1) as port:
        port.dtr = False
        port.rts = False

        def collect(seconds):
            data = bytearray()
            until = time.monotonic() + seconds
            while time.monotonic() < until:
                data.extend(port.read(port.in_waiting or 1))
            for secret in secrets:
                if secret in data:
                    raise RuntimeError('Secret appeared in serial output (suppressed)')
            if b'PWM update fault' in data or b'Guru Meditation' in data:
                raise RuntimeError('Device fault observed (diagnostics suppressed)')
            return bytes(data)

        def send(command, seconds=1.3):
            port.write(command + b'\n')
            port.flush()
            return collect(seconds)

        def status():
            return send(b'status', .4)

        def reset():
            port.dtr = False
            port.rts = True
            time.sleep(.15)
            port.rts = False
            data = collect(3)
            assert b'Serial CLI ready' in data, 'Normal firmware boot banner missing'
            return data

        def wait_online(timeout=50):
            deadline = time.monotonic() + timeout
            while time.monotonic() < deadline:
                data = status()
                if b'WiFi=connected' in data and b'time=valid' in data:
                    return
                collect(.5)
            raise RuntimeError('Device did not regain WiFi and NTP within test deadline')

        try:
            reset()
            assert b'time set' in send(b'help', .4)
            initial = status()
            assert b'hour=auto' in initial and b'minute=auto' in initial and b'PWM=ready' in initial
            for command, expected in [
                (b'time set 0 0', (b'hour=manual 0.000', b'minute=manual 0.000')),
                (b'time set 24 60', (b'hour=manual 24.000', b'minute=manual 60.000')),
                (b'time set 12 30', (b'hour=manual 12.000', b'minute=manual 30.000')),
                (b'time minute 15', (b'hour=manual 12.000', b'minute=manual 15.000'))]:
                assert b'OK Instrument' in send(command)
                state = status()
                assert all(item in state for item in expected), 'Override status mismatch'
            assert b'ERROR' in send(b'time set 25 30', .3)
            assert b'hour=manual 12.000' in status()
            send(b'time auto')
            send(b'time hour 6')
            state = status()
            assert b'hour=manual 6.000' in state and b'minute=auto' in state
            reset()
            state = status()
            assert b'hour=auto' in state and b'minute=auto' in state
            wait_online()
            print('PASS: CLI help/status, endpoints 0/24/60, fixed/channel values, invalid input, auto and reset; PWM ready.')

            def quote(value):
                return b'"' + value.replace(b'\\', b'\\\\').replace(b'"', b'\\"') + b'"'

            # Use real, existing local credentials; never print them or raw Serial.
            response = send(b'wifi set ' + quote(ssid) + b' ' + quote(password), 1)
            assert b'PENDING' in response, 'Credential submission not accepted'
            response += collect(18)
            assert b'OK WiFi: saved persistently' in response, 'Persistent save not confirmed'
            reset()
            wait_online()
            print('PASS: real CLI credential candidate connected with IP, saved, rebooted and regained WiFi/NTP.')

            fake_password = b'cli-fake-password'
            secrets.append(fake_password)
            response = send(b'wifi set "GaugeClock-CLI-absent-test" "' + fake_password + b'"', 1)
            assert b'PENDING' in response
            response += collect(17)
            assert b'connection failed; previous settings retained' in response
            reset()
            wait_online()
            print('PASS: failed candidate timed out; reset retained working stored credentials.')

            assert b'PENDING' in send(b'wifi set "GaugeClock-CLI-absent-test" "' + fake_password + b'"', .2)
            reset()
            wait_online()
            print('PASS: reset before candidate success retained working credentials.')
            send(b'time auto', .2)
            send(b'wifi cancel', .2)
            state = status()
            assert b'hour=auto' in state and b'minute=auto' in state
            assert b'setup=closed' in state and b'WiFi=connected' in state and b'PWM=ready' in state
            print('PASS: final state automatic, connected, PWM ready, setup closed; COM10 released on exit.')
            print('LIMIT: serial/firmware observation only; no visual pointer or electrical PWM/current measurement.')
        finally:
            # Best effort leaves no calibration override or pending test candidate.
            port.write(b'time auto\nwifi cancel\n')
            port.flush()
            collect(.3)


if __name__ == '__main__':
    try:
        main()
    except Exception as error:
        # Assertion messages contain only static diagnostics, never raw replies.
        print('FAIL:', type(error).__name__, str(error) if isinstance(error, (AssertionError, RuntimeError)) else 'Hardware transport/configuration failure; details suppressed')
        raise SystemExit(1)

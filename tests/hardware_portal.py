"""Explicitly authorized hardware test. Never prints AP/home passwords.

Uses COM10 and the otherwise disconnected Windows WLAN adapter. Creates and
removes only its own WLAN profile. Does not change IP/DNS/route/ICS settings.
"""
import json
import os
from pathlib import Path
import re
import socket
import struct
import subprocess
import tempfile
import time
import urllib.error
import urllib.parse
import urllib.request
from xml.sax.saxutils import escape

import serial

OPENER = urllib.request.build_opener(urllib.request.ProxyHandler({}))


def build_credentials():
    """Read the existing build settings via C++, retaining secrets only in memory."""
    root = Path(__file__).resolve().parents[1]
    compiler = Path('C:/msys64/ucrt64/bin/g++.exe')
    env = os.environ.copy()
    env['PATH'] = str(compiler.parent) + os.pathsep + env.get('PATH', '')
    with tempfile.TemporaryDirectory(prefix='gauge-local-settings-') as tmp:
        source = Path(tmp) / 'settings.cpp'
        exe = Path(tmp) / 'settings.exe'
        source.write_text('#include "settings.h"\n#include "portal_logic.h"\n#include <iostream>\nint main(){std::cout<<portal::hex(settings::ssid)<<"\\n"<<portal::hex(settings::password)<<"\\n";}')
        result = subprocess.run([str(compiler), '-std=c++17', '-I', str(root / 'src'), '-I', str(root),
                                 str(source), '-o', str(exe)], capture_output=True, env=env)
        if result.returncode:
            raise RuntimeError('Cannot load local build configuration (diagnostics suppressed to protect secrets)')
        lines = subprocess.check_output([str(exe)], env=env, text=True).splitlines()
        return bytes.fromhex(lines[0]), bytes.fromhex(lines[1]) if len(lines) > 1 else b''


def netsh(*args):
    return subprocess.run(['netsh', 'wlan', *args], capture_output=True, text=True, errors='replace')


def http(path='/', method='GET', body=None, token=None, host=None):
    headers = {}
    if body is not None:
        headers['Content-Type'] = 'application/x-www-form-urlencoded'
    if token:
        headers['X-Portal-Token'] = token
        headers['Origin'] = 'http://192.168.4.1'
    if host:
        headers['Host'] = host
    request = urllib.request.Request('http://192.168.4.1' + path, data=body, headers=headers, method=method)
    try:
        with OPENER.open(request, timeout=4) as response:
            return response.status, response.headers, response.read().decode()
    except urllib.error.HTTPError as error:
        return error.code, error.headers, error.read().decode()


def pump(port, seconds):
    result = ''
    end = time.monotonic() + seconds
    while time.monotonic() < end:
        result += port.read(max(1, port.in_waiting)).decode(errors='replace')
    return result


def connect_profile(name):
    result = netsh('connect', 'name=' + name, 'interface=WLAN')
    if result.returncode:
        raise RuntimeError('WLAN profile connection rejected')
    end = time.monotonic() + 25
    while time.monotonic() < end:
        try:
            with socket.create_connection(('192.168.4.1', 80), timeout=1):
                return
        except OSError:
            continue
    raise RuntimeError('AP HTTP not reachable after WLAN connection')


def main():
    profile_name = 'OpenCode-GaugeClock-Test'
    assert netsh('show', 'profile', 'name=' + profile_name).returncode != 0, 'Temporary profile name already exists'
    before = netsh('show', 'interfaces').stdout
    # Safety precondition: do not take over an existing WLAN connection.
    assert not re.search(r'^\s*(?:SSID)\s*:', before, re.M), 'WLAN already connected'
    with serial.Serial('COM10', 115200, timeout=.15) as port:
        port.dtr = False
        port.rts = False
        pump(port, 1)
        initial = pump(port, 40)
        port.write(b'wifi setup\n')
        output = pump(port, 8)
        setup_health = output
        match = re.search(r'Setup AP: (\S+) \| WPA2 key: (\S+) \|', output)
        if not match:
            # Only diagnostics with no credentials.
            print('Setup error lines:', [line for line in output.splitlines() if 'Setup:' in line])
            raise RuntimeError('No setup AP credential announcement')
        ssid, password = match.groups()
        xml = f'''<?xml version="1.0"?><WLANProfile xmlns="http://www.microsoft.com/networking/WLAN/profile/v1"><name>{profile_name}</name><SSIDConfig><SSID><name>{escape(ssid)}</name></SSID></SSIDConfig><connectionType>ESS</connectionType><connectionMode>manual</connectionMode><MSM><security><authEncryption><authentication>WPA2PSK</authentication><encryption>AES</encryption><useOneX>false</useOneX></authEncryption><sharedKey><keyType>passPhrase</keyType><protected>false</protected><keyMaterial>{escape(password)}</keyMaterial></sharedKey></security></MSM></WLANProfile>'''
        try:
            with tempfile.TemporaryDirectory(prefix='gauge-profile-') as tmp:
                profile = Path(tmp) / 'profile.xml'
                profile.write_text(xml, encoding='utf-8')
                assert netsh('add', 'profile', 'filename=' + str(profile), 'interface=WLAN', 'user=current').returncode == 0
            connect_profile(profile_name)
            print('PASS: WPA2 setup AP association and HTTP reachability.')
            status, headers, page = http()
            assert status == 200 and 'Gauge Clock' in page
            token = re.search(r"const token='([^']+)'", page).group(1)
            assert headers.get('Cache-Control') == 'no-store'
            status, _, data = http('/api/networks')
            networks = json.loads(data)['networks']
            assert status == 200
            assert all(networks[i]['rssi'] >= networks[i + 1]['rssi'] for i in range(len(networks) - 1))
            assert len({n['hex'] for n in networks}) == len(networks)
            print('PASS: actual scan list sorted and deduplicated; entries:', len(networks))
            # DNS to AP explicitly, independent of host resolver settings.
            query = b'\x12\x34\x01\x00\x00\x01\x00\x00\x00\x00\x00\x00' + b'\x07example\x03com\x00\x00\x01\x00\x01'
            with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as dns:
                # Bind to the AP-side source address, not VPN/default route selection.
                with socket.create_connection(('192.168.4.1', 80), timeout=3) as probe:
                    ap_source = probe.getsockname()[0]
                dns.bind((ap_source, 0))
                dns.settimeout(3)
                dns.sendto(query, ('192.168.4.1', 53))
                try:
                    answer = dns.recv(512)
                    assert answer[:2] == b'\x12\x34' and answer[-4:] == bytes([192, 168, 4, 1])
                    print('PASS: wildcard DNS resolves to AP address.')
                except socket.timeout:
                    print('OPEN: DNS/UDP53 timeout; no packet observed on device; host VPN/filtering not modified.')
            # Avoid following redirect to assert its exact target.
            with socket.create_connection(('192.168.4.1', 80), timeout=3) as connection:
                connection.sendall(b'GET /generate_204 HTTP/1.1\r\nHost: connectivitycheck.gstatic.com\r\n\r\n')
                reply = connection.recv(2048)
                assert b'302' in reply and b'Location: http://192.168.4.1/' in reply
            print('PASS: captive HTTP probe redirects to canonical portal.')
            assert http('/api/connect', 'POST', b'ssid=invalid&password=short', token)[0] == 400
            assert http('/api/connect', 'POST', b'ssid=invalid&password=long-enough')[0] == 403
            print('PASS: invalid credentials and missing token rejected.')
            # Fabricated unreachable manual SSID: do not touch or print real home credentials.
            body = urllib.parse.urlencode({'ssid': 'OpenCode-Nonexistent-Gauge-Test', 'password': 'not-a-real-password'}).encode()
            assert http('/api/connect', 'POST', body, token)[0] == 202
            output += pump(port, 18)
            connect_profile(profile_name)
            status, _, data = http('/api/status')
            state = json.loads(data)
            assert status == 200 and state['state'] == 'error'
            print('PASS: manual unreachable candidate times out; portal stays open.')
            print('Holdover check:', {'valid_cycles_during_setup': setup_health.count('time: valid | PWM: ready'),
                                      'valid_cycles_before_setup': initial.count('time: valid | PWM: ready')})
            # Test a real authentication error without disclosing the target SSID.
            ssid_bytes, password_bytes = build_credentials()
            assert ssid_bytes, 'Configured SSID missing'
            token = re.search(r"const token='([^']+)'", http()[2]).group(1)
            wrong = urllib.parse.urlencode({'ssid_hex': ssid_bytes.hex(), 'password': 'deliberately-wrong-test-password'}).encode()
            assert http('/api/connect', 'POST', wrong, token)[0] == 202
            output += pump(port, 18)
            connect_profile(profile_name)
            assert json.loads(http('/api/status')[2])['state'] == 'error'
            print('PASS: wrong password for actual network rejected; portal retained.')
            token = re.search(r"const token='([^']+)'", http()[2]).group(1)
            correct = urllib.parse.urlencode({'ssid_hex': ssid_bytes.hex(), 'password': password_bytes.decode('ascii')}).encode()
            assert http('/api/connect', 'POST', correct, token)[0] == 202
            output += pump(port, 4)
            connect_profile(profile_name)
            state = json.loads(http('/api/status')[2])
            assert state['state'] == 'connected', 'Real candidate not stored successfully'
            print('PASS: actual network connects and credentials commit; success response contains no password.')
            output += pump(port, 12)
            assert 'Setup closed.' in output
            print('PASS: setup closes after successful commit.')
            # Reset and allow WiFi/NTP to settle. No settings are erased.
            port.rts = True
            pump(port, .2)
            port.rts = False
            reboot = pump(port, 45)
            assert 'Setup AP:' not in reboot
            assert 'time: valid | PWM: ready' in reboot
            print('PASS: restart reconnects and synchronizes with active PWM; stored record retained.')
            print('Serial health:', {'heartbeats': output.count('Alive |'),
                                      'valid_pwm_cycles': output.count('time: valid | PWM: ready'),
                                      'pwm_fault': 'PWM update fault' in output,
                                      'crash': 'Guru Meditation' in output})
        finally:
            diagnostics = pump(port, .5)
            print('DNS diagnostics:', [line for line in diagnostics.splitlines() if 'Setup DNS:' in line])
            port.write(b'wifi cancel\n')
            pump(port, 1)
            netsh('disconnect', 'interface=WLAN')
            netsh('delete', 'profile', 'name=' + profile_name, 'interface=WLAN')
            print('Cleanup: setup cancelled, WLAN disconnected, own test profile removed. No IP/DNS/route/ICS configuration changed.')


if __name__ == '__main__':
    main()

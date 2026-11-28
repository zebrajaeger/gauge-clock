"""Local browser fixture with fabricated data only: python tests/portal_fixture.py."""
from http.server import BaseHTTPRequestHandler, HTTPServer
from pathlib import Path

PAGE = (Path(__file__).resolve().parents[1] / 'src/portal_page.h').read_text(encoding='utf-8').split('R"PORTAL(', 1)[1].split(')PORTAL"', 1)[0]


class Handler(BaseHTTPRequestHandler):
    def do_GET(self):
        body = PAGE.replace('__PORTAL_TOKEN__', 'fixture-token').encode()
        self.send_response(200)
        self.send_header('Content-Type', 'text/html; charset=utf-8')
        self.end_headers()
        self.wfile.write(body)

    def log_message(self, *args):
        pass


HTTPServer(('127.0.0.1', 8765), Handler).serve_forever()

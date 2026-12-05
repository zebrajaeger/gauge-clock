// LAN-only, temporary experiment server. No file serving or credentials.
const http = require('node:http');
const fs = require('node:fs');
const path = require('node:path');
const host = process.env.GAUGE_TRAFFIC_HOST || '192.168.178.22';
const port = 8766;
const log = path.join(__dirname, '..', '.pio', 'http-traffic.jsonl');
fs.mkdirSync(path.dirname(log), { recursive: true });
const payload = Buffer.alloc(16 * 1024, 0x55);
const started = Date.now();
let accepted = 0, completed = 0, bytes = 0, previous = 0;
const server = http.createServer((req, res) => {
  if (req.method !== 'GET' || req.url !== '/load') {
    res.writeHead(404); res.end(); return;
  }
  ++accepted;
  res.writeHead(200, { 'Content-Type': 'application/octet-stream',
    'Content-Length': payload.length, 'Cache-Control': 'no-store', 'Connection': 'close' });
  res.on('finish', () => { ++completed; bytes += payload.length; });
  res.end(payload);
});
server.requestTimeout = 2000;
server.headersTimeout = 2000;
server.maxConnections = 4;
server.listen(port, host, () => console.log(`Traffic server: http://${host}:${port}/load; 16384 bytes/request; log ${log}`));
const interval = setInterval(() => {
  const row = { elapsed_s: Math.floor((Date.now() - started) / 1000), accepted, completed,
    interval_requests: completed - previous, response_bytes: bytes };
  previous = completed;
  fs.appendFileSync(log, JSON.stringify(row) + '\n');
  if (row.interval_requests) console.log(JSON.stringify(row));
}, 1000);
// Self-stop after 15 minutes even if an experiment is interrupted.
const stop = () => { clearInterval(interval); server.close(); server.closeAllConnections(); };
setTimeout(stop, 15 * 60 * 1000).unref();
process.on('SIGINT', stop);

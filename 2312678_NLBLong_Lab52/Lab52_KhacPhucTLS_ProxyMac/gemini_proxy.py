#!/usr/bin/env python3
"""Local-only Wokwi-to-Gemini relay for debugging Lab52.

Run: python3 gemini_proxy.py
The API key is read once, invisibly, from the terminal (never written to disk).
The simulated ESP32 posts JSON through host.wokwi.internal:8787.
The Mac forwards that JSON to Google's real Gemini HTTPS API.
"""
import getpass
import ipaddress
import json
import re
import urllib.request
import urllib.error
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer

ALLOWED_SUBNET = ipaddress.ip_network('10.13.37.0/24')
API_KEY = getpass.getpass('Gemini API key (an khi nhap): ').strip()
if not API_KEY:
    raise SystemExit('Chua nhap API key!')

class Handler(BaseHTTPRequestHandler):
    def do_POST(self):
        try:
            address = ipaddress.ip_address(self.client_address[0])
            if not (address.is_loopback or address in ALLOWED_SUBNET):
                return self.send_json(403, {'error':'Forbidden local gateway source'})
            if self.path != '/generate':
                return self.send_json(404, {'error':'Not found'})
            if self.headers.get('Content-Type','').split(';')[0].strip() != 'application/json':
                return self.send_json(415, {'error':'Expected application/json'})
            try:
                length = int(self.headers.get('Content-Length','0'))
            except ValueError:
                return self.send_json(400, {'error':'Invalid length'})
            if length <= 0 or length > 8192:
                return self.send_json(413, {'error':'Request size not allowed'})
            body = self.rfile.read(length)
            try:
                json.loads(body)
            except (ValueError, UnicodeDecodeError):
                return self.send_json(400, {'error':'Invalid JSON'})
            model = self.headers.get('X-Gemini-Model','gemini-2.5-flash').strip()
            if not re.fullmatch(r'[A-Za-z0-9_.-]{1,80}', model):
                return self.send_json(400, {'error':'Invalid model'})
            url = f'https://generativelanguage.googleapis.com/v1beta/models/{model}:generateContent'
            request = urllib.request.Request(url, data=body, headers={
                'Content-Type':'application/json',
                'x-goog-api-key': API_KEY,
                'User-Agent':'Lab52-Wokwi-Debug-Relay/1.0'
            }, method='POST')
            try:
                with urllib.request.urlopen(request, timeout=40) as response:
                    data = response.read(65536)
                    code = response.status
            except urllib.error.HTTPError as exc:
                code = exc.code
                data = exc.read(8192)
            except Exception as exc:
                print(f'[PROXY] Error connecting to Google: {type(exc).__name__}: {exc}', flush=True)
                return self.send_json(502, {'error':'Upstream HTTPS unavailable; check Mac internet/TLS'})
            self.send_response(code)
            self.send_header('Content-Type','application/json; charset=utf-8')
            self.send_header('Content-Length',str(len(data)))
            self.end_headers()
            self.wfile.write(data)
            print(f'[PROXY] Gemini HTTP {code} -> {len(data)} bytes',flush=True)
        except (BrokenPipeError, ConnectionResetError):
            print('[PROXY] ESP32 disconnected',flush=True)

    def send_json(self,code,obj):
        data=json.dumps(obj).encode('utf-8')
        self.send_response(code)
        self.send_header('Content-Type','application/json')
        self.send_header('Content-Length',str(len(data)))
        self.end_headers()
        self.wfile.write(data)

    def log_message(self,fmt,*args):
        # Only log status; do not print request payloads or keys.
        print('[PROXY]',fmt%args,flush=True)

print('Proxy listening at http://host.wokwi.internal:8787/generate',flush=True)
print('Keep this terminal open while running Wokwi. Ctrl+C to stop.',flush=True)
ThreadingHTTPServer(('0.0.0.0',8787),Handler).serve_forever()

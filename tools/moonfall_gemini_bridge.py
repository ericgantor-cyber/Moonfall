"""Opt-in single-user Moonfall Gemini bridge. Python 3.10+, stdlib only."""
import getpass
import hmac
import json
import os
import re
import time
from http.server import BaseHTTPRequestHandler, HTTPServer
from urllib.request import Request, build_opener, HTTPRedirectHandler, ProxyHandler
from urllib.error import HTTPError, URLError

HOST = "127.0.0.1"
PORT = 11435
PATH = "/moonfall/dialogue"
MAX_REQUEST = 32768
MAX_RESPONSE = 65536
DEFAULT_MODEL = "gemini-3.5-flash-lite"
SYSTEM_PREFIX = "You are a fictional Moonfall resident."

class NoRedirect(HTTPRedirectHandler):
    def redirect_request(self, req, fp, code, msg, headers, newurl):
        return None

# Never follow an upstream redirect or inherit an HTTP proxy.
OPENER = build_opener(ProxyHandler({}), NoRedirect())

def bounded_text(value, limit):
    if not isinstance(value, str) or not value.strip() or len(value) > limit:
        raise ValueError("invalid text")
    return value

def translate(payload):
    if not isinstance(payload, dict) or payload.get("stream") is not False:
        raise ValueError("invalid request")
    messages = payload.get("messages")
    if not isinstance(messages, list) or len(messages) not in (2, 4, 6, 8):
        raise ValueError("invalid history")
    contents = []
    for index, item in enumerate(messages):
        if not isinstance(item, dict) or set(item) != {"role", "content"}:
            raise ValueError("invalid message")
        expected = "system" if index == 0 else "user" if index % 2 else "assistant"
        if item["role"] != expected:
            raise ValueError("invalid role order")
        text = bounded_text(item["content"], 2048 if index == 0 else 512)
        if index == 0:
            if not text.startswith(SYSTEM_PREFIX):
                raise ValueError("invalid context")
            system = text
        else:
            contents.append({"role": "user" if expected == "user" else "model",
                             "parts": [{"text": text}]})
    return {"systemInstruction": {"parts": [{"text": system}]},
            "contents": contents,
            "generationConfig": {"maxOutputTokens": 256, "temperature": 0.7}}

def extract_reply(payload):
    if not isinstance(payload, dict):
        raise ValueError("invalid upstream response")
    candidates = payload.get("candidates")
    if not isinstance(candidates, list) or not candidates:
        raise ValueError("no reply")
    candidate = candidates[0]
    if not isinstance(candidate, dict) or candidate.get("finishReason") != "STOP":
        raise ValueError("incomplete or blocked reply")
    content = candidate.get("content")
    if not isinstance(content, dict) or not isinstance(content.get("parts"), list):
        raise ValueError("no parts")
    text = " ".join(p["text"] for p in content["parts"]
                    if isinstance(p, dict) and isinstance(p.get("text"), str)
                    and not p.get("thought", False))
    text = " ".join(text.split())[:512].strip()
    return bounded_text(text, 512)

def generate(payload, key, model, opener=OPENER):
    if not re.fullmatch(r"gemini-[a-z0-9.-]{1,64}", model):
        raise ValueError("invalid model")
    url = "https://generativelanguage.googleapis.com/v1beta/models/" + model + ":generateContent"
    req = Request(url, data=json.dumps(translate(payload)).encode("utf-8"),
                  headers={"Content-Type": "application/json", "x-goog-api-key": key},
                  method="POST")
    with opener.open(req, timeout=18) as response:
        data = response.read(MAX_RESPONSE + 1)
    if len(data) > MAX_RESPONSE:
        raise ValueError("oversize response")
    return extract_reply(json.loads(data))

class Bridge(HTTPServer):
    def __init__(self, token, key, model):
        super().__init__((HOST, PORT), Handler)
        self.token, self.key, self.model = token, key, model
        self.last_call = -float("inf")

    def get_request(self):
        connection, address = super().get_request()
        connection.settimeout(5)
        return connection, address

class Handler(BaseHTTPRequestHandler):
    def log_message(self, *args):
        pass  # No request, reply, token, key or upstream body logging.

    def reply(self, status, payload):
        data = json.dumps(payload).encode("utf-8")
        try:
            self.send_response(status)
            self.send_header("Content-Type", "application/json")
            self.send_header("Content-Length", str(len(data)))
            self.send_header("Cache-Control", "no-store")
            self.send_header("Connection", "close")
            self.end_headers()
            self.wfile.write(data)
        except OSError:
            pass
        self.close_connection = True

    def do_POST(self):
        # Loopback-only, fixed route, shared random session token, no browser origins.
        if (self.path != PATH or self.headers.get("Host") != f"{HOST}:{PORT}"
                or self.headers.get("Origin") is not None
                or not hmac.compare_digest(self.headers.get("X-Moonfall-Bridge-Token", "").encode(),
                                           self.server.token.encode())):
            self.reply(403, {"error": "bridge authorization failed"})
            return
        try:
            size = int(self.headers.get("Content-Length", "0"))
            if (self.headers.get("Transfer-Encoding") is not None
                    or self.headers.get_content_type() != "application/json"
                    or not 0 < size <= MAX_REQUEST):
                raise ValueError("invalid body")
            raw = self.rfile.read(size)
            if len(raw) != size:
                raise ValueError("incomplete body")
            payload = json.loads(raw)
            translate(payload)  # Validate before making a billable request.
        except (ValueError, OSError, UnicodeError):
            self.reply(400, {"error": "invalid dialogue"})
            return
        now = time.monotonic()
        if now - self.server.last_call < 2:
            self.reply(429, {"error": "bridge cooldown"})
            return
        self.server.last_call = now
        try:
            answer = generate(payload, self.server.key, self.server.model)
        except (HTTPError, URLError, OSError, ValueError, UnicodeError):
            self.reply(502, {"error": "Gemini unavailable"})
            return
        self.reply(200, {"message": {"content": answer}})

def main():
    token = os.environ.get("MOONFALL_GEMINI_BRIDGE_TOKEN", "")
    if not re.fullmatch(r"[A-Za-z0-9_-]{32,128}", token):
        raise SystemExit("Set a random MOONFALL_GEMINI_BRIDGE_TOKEN first.")
    model = os.environ.get("MOONFALL_GEMINI_MODEL", DEFAULT_MODEL)
    if not re.fullmatch(r"gemini-[a-z0-9.-]{1,64}", model):
        raise SystemExit("Invalid MOONFALL_GEMINI_MODEL.")
    # Prompt privately, rather than exposing the Google key to the game process.
    key = getpass.getpass("Gemini API key (hidden): ").strip()
    if not key or len(key) > 256 or not key.isascii() or not key.isprintable():
        raise SystemExit("Invalid Gemini API key.")
    with Bridge(token, key, model) as server:
        print(f"Moonfall Gemini bridge ready at {HOST}:{PORT}. Ctrl+C to stop.")
        try:
            server.serve_forever()
        except KeyboardInterrupt:
            pass

if __name__ == "__main__":
    main()

"""Run both development tools on loopback. Review data stays under local/."""
import argparse
import json
import mimetypes
import os
import re
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from threading import Lock
from urllib.parse import urlsplit

ROOT = Path(__file__).resolve().parents[1]
VOTES = ROOT/"local"/"selections.json"
LOCK = Lock()
ROUTES = {"preview":ROOT/"tools/preview", "gallery":ROOT/"tools/buddy-gallery",
          "branding":ROOT/"assets/branding", "reference":ROOT/"local/reference"}

def votes():
    return json.loads(VOTES.read_text()) if VOTES.exists() else {}

class Studio(BaseHTTPRequestHandler):
    def reply(self, data, mime, code=200):
        self.send_response(code)
        self.send_header("Content-Type", mime)
        self.send_header("Content-Length", str(len(data)))
        self.send_header("Cache-Control", "no-cache")
        self.send_header("X-Content-Type-Options", "nosniff")
        self.end_headers()
        self.wfile.write(data)

    def do_GET(self):
        path = urlsplit(self.path).path
        if path in ("/", "/gallery", "/preview"):
            self.send_response(302)
            self.send_header("Location", "/preview/" if path == "/" else path + "/")
            self.end_headers()
            return
        if path == "/selections":
            self.reply(json.dumps(votes()).encode(), "application/json")
            return
        if path == "/studio.css":
            self.reply((ROOT/"tools/studio.css").read_bytes(), "text/css")
            return
        parts = path.strip("/").split("/")
        if len(parts) == 1:
            parts.append("index.html")
        if len(parts)!=2 or parts[0] not in ROUTES or not re.fullmatch(r"[A-Za-z0-9_-]+\.[a-zA-Z0-9]+",parts[1]):
            self.send_error(404)
            return
        file = ROUTES[parts[0]] / parts[1]
        if not file.is_file():
            self.send_error(404)
            return
        self.reply(file.read_bytes(),mimetypes.guess_type(file.name)[0] or "application/octet-stream")

    def do_POST(self):
        port = self.server.server_port
        expected = f"127.0.0.1:{port}"
        if (self.path != "/selections" or self.headers.get("Host") != expected
                or self.headers.get("Origin") != "http://" + expected):
            self.send_error(403)
            return
        try:
            length = int(self.headers.get("Content-Length", "0"))
            if not 0 < length <= 1024:
                raise ValueError
            payload = json.loads(self.rfile.read(length))
            key, choice = payload["id"], payload["choice"]
            if not re.fullmatch(r"[\w-]{1,100}", key) or choice not in ("Approved","Rejected","Maybe","Unreviewed"):
                raise ValueError
            with LOCK:
                state = votes()
                if choice == "Unreviewed":
                    state.pop(key,None)
                else:
                    state[key] = choice
                VOTES.parent.mkdir(exist_ok=True)
                temp = VOTES.with_suffix(".tmp")
                with temp.open("w") as out:
                    json.dump(state,out,indent=2)
                    out.flush()
                    os.fsync(out.fileno())
                temp.replace(VOTES)
            self.reply(json.dumps(state).encode(), "application/json")
        except (ValueError, KeyError, TypeError):
            self.send_error(400)

if __name__ == "__main__":
    opt = argparse.ArgumentParser()
    opt.add_argument("--port",type=int,default=8742)
    args = opt.parse_args()
    ThreadingHTTPServer(("127.0.0.1",args.port),Studio).serve_forever()


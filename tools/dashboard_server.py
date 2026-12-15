#!/usr/bin/env python3
"""Live dashboard server for OBS Phone (owner forum + static files).

Serves the repo root (dashboard.html, status.json, ...) and accepts
POST /api/answer {"id": "q1", "answer": "..."} from the dashboard's
question forms. Answers are written into status.json questions[] so
agents/coordinator can read them on the next sync. Local/LAN use only.

Usage: python3 tools/dashboard_server.py [port]   (default 8123, binds 0.0.0.0)
"""
import json
import os
import sys
import threading
from datetime import datetime, timezone
from http.server import SimpleHTTPRequestHandler, ThreadingHTTPServer

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
STATUS = os.path.join(ROOT, "status.json")
LOCK = threading.Lock()


class Handler(SimpleHTTPRequestHandler):
    def __init__(self, *args, **kwargs):
        super().__init__(*args, directory=ROOT, **kwargs)

    def log_message(self, fmt, *args):  # keep console quiet-ish
        sys.stderr.write("[dash] " + (fmt % args) + "\n")

    def do_POST(self):
        if self.path.rstrip("/") == "/api/ask":
            # DM-style owner->agent message: {"agent": "Tester", "text": "..."}
            length = int(self.headers.get("Content-Length") or 0)
            try:
                body = json.loads(self.rfile.read(length) or b"{}")
            except Exception:
                self.send_error(400, "bad json")
                return
            agent = str(body.get("agent", "")).strip()
            text = str(body.get("text", "")).strip()
            if not agent or not text:
                self.send_error(400, "missing agent/text")
                return
            with LOCK:
                with open(STATUS, encoding="utf-8") as f:
                    data = json.load(f)
                inbox = data.setdefault("inbox", [])
                entry = {"id": f"dm-{len(inbox) + 1}", "agent": agent,
                         "text": text, "reply": "",
                         "ts": datetime.now(timezone.utc).isoformat()}
                inbox.append(entry)
                with open(STATUS, "w", encoding="utf-8") as f:
                    json.dump(data, f, indent=2, ensure_ascii=False)
            payload = json.dumps({"ok": True, "entry": entry}).encode()
            self.send_response(200)
            self.send_header("Content-Type", "application/json")
            self.send_header("Content-Length", str(len(payload)))
            self.end_headers()
            self.wfile.write(payload)
            return
        if self.path.rstrip("/") != "/api/answer":
            self.send_error(404)
            return
        length = int(self.headers.get("Content-Length") or 0)
        try:
            body = json.loads(self.rfile.read(length) or b"{}")
        except Exception:
            self.send_error(400, "bad json")
            return
        qid, answer = str(body.get("id", "")), str(body.get("answer", "")).strip()
        if not qid or not answer:
            self.send_error(400, "missing id/answer")
            return
        with LOCK:
            with open(STATUS, encoding="utf-8") as f:
                data = json.load(f)
            hit = False
            for q in data.get("questions", []):
                if str(q.get("id")) == qid:
                    q["answer"] = answer
                    q["answeredAt"] = datetime.now(timezone.utc).isoformat()
                    hit = True
                    break
            if not hit:
                data.setdefault("questions", []).append(
                    {"id": qid, "from": "@coordinator", "text": "(new)", "answer": answer})
            with open(STATUS, "w", encoding="utf-8") as f:
                json.dump(data, f, indent=2, ensure_ascii=False)
        payload = json.dumps({"ok": True, "id": qid}).encode()
        self.send_response(200)
        self.send_header("Content-Type", "application/json")
        self.send_header("Content-Length", str(len(payload)))
        self.end_headers()
        self.wfile.write(payload)


if __name__ == "__main__":
    port = int(sys.argv[1]) if len(sys.argv) > 1 else 8123
    server = ThreadingHTTPServer(("0.0.0.0", port), Handler)
    print(f"dashboard on http://0.0.0.0:{port}/dashboard.html (root={ROOT})", flush=True)
    server.serve_forever()

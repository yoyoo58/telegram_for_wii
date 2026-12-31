# SPDX-License-Identifier: GPL-3.0-only
import json
import os
from http.server import BaseHTTPRequestHandler, HTTPServer
import work

HOST = "0.0.0.0"
PORT = int(os.getenv("WIILEGRAM_PORT", "8080"))


class Handler(BaseHTTPRequestHandler):
    def _send_json(self, code: int, payload: object) -> None:
        raw = json.dumps(payload, ensure_ascii=False).encode("utf-8")
        self.send_response(code)
        self.send_header("Content-Type", "application/json; charset=utf-8")
        self.send_header("Content-Length", str(len(raw)))
        self.end_headers()
        self.wfile.write(raw)

    def do_GET(self) -> None:
        path = self.path.split("?", 1)[0]
        if path != "/api/dialogs":
            self._send_json(404, {"error": "not found"})
            return

        dialogs = work.get_dialogs()
        data = [
            {
                "id": d.id,
                "name": d.name or "",
                "username": getattr(d.entity, "username", None) or "",
            }
            for d in dialogs
        ]
        self._send_json(200, data)

    def do_POST(self) -> None:
        path = self.path.split("?", 1)[0]
        if path != "/api/send":
            self._send_json(404, {"error": "not found"})
            return

        length = int(self.headers.get("Content-Length", "0"))
        raw_body = self.rfile.read(length)
        try:
            data = json.loads(raw_body.decode("utf-8"))
        except Exception:
            self._send_json(400, {"error": "invalid json"})
            return

        to = data.get("to")
        text = data.get("text")
        if to is None or not text:
            self._send_json(400, {"error": "missing 'to' or 'text'"})
            return

        ok = work.send_message(to, text)
        self._send_json(200 if ok else 404, {"ok": ok, "to": to})

    def log_message(self, fmt: str, *args: object) -> None:
        print(f"[http] {self.address_string()} - {fmt % args}")


def main() -> None:
    server = HTTPServer((HOST, PORT), Handler)
    print(f"wiilegram server listening on http://{HOST}:{PORT}")
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        pass
    finally:
        server.server_close()


if __name__ == "__main__":
    main()
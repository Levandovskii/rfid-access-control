import json
import sys
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from urllib.parse import urlparse

API_KEY = "dev-key"
OPEN_DURATION_MS = 3000


class State:
    allowed = {uid.upper(): "Test user" for uid in sys.argv[1:]}
    pending = []
    nextId = 1


class Handler(BaseHTTPRequestHandler):
    def do_POST(self):
        path = urlparse(self.path).path
        if path == "/api/device/open":
            self.enqueueOpen()
            return
        if not self.isAuthorized():
            self.reply(401, {"error": "unauthorized"})
            return
        if path == "/api/access/check":
            self.checkAccess()
            return
        self.reply(404, {"error": "not found"})

    def do_GET(self):
        path = urlparse(self.path).path
        if not self.isAuthorized():
            self.reply(401, {"error": "unauthorized"})
            return
        if path != "/api/device/commands":
            self.reply(404, {"error": "not found"})
            return
        if not State.pending:
            self.send_response(204)
            self.end_headers()
            return
        self.reply(200, State.pending.pop(0))

    def isAuthorized(self):
        return self.headers.get("X-Api-Key") == API_KEY

    def checkAccess(self):
        length = int(self.headers.get("Content-Length", 0))
        body = json.loads(self.rfile.read(length))
        uid = body.get("uid", "").upper()
        name = State.allowed.get(uid)
        print(f"check uid={uid} allowed={name is not None}")
        self.reply(200, {"allowed": name is not None, "name": name or ""})

    def enqueueOpen(self):
        command = {"id": State.nextId, "type": "open", "durationMs": OPEN_DURATION_MS}
        State.nextId += 1
        State.pending.append(command)
        print(f"queued command {command['id']}")
        self.reply(200, command)

    def reply(self, status, payload):
        data = json.dumps(payload).encode()
        self.send_response(status)
        self.send_header("Content-Type", "application/json")
        self.send_header("Content-Length", str(len(data)))
        self.end_headers()
        self.wfile.write(data)


if __name__ == "__main__":
    print(f"allowed uids: {list(State.allowed)}")
    ThreadingHTTPServer(("0.0.0.0", 5000), Handler).serve_forever()

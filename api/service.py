"""One process, one background loop per feed. HTTP reads only snapshots."""
import hmac
import vida
import agenda
import json
import logging
import os
from threading import Lock, Thread
import time
import urllib.request
from urllib.parse import urlsplit


class NoRedirect(urllib.request.HTTPRedirectHandler):
    def redirect_request(self, *args, **kwargs):
        return None


def fit(env, start):
    def reply(status, data=b""):
        start(status, [("Content-Type", "text/plain"), ("Cache-Control", "no-store"),
                       ("Content-Length", str(len(data)))])
        return [data]

    if env["REQUEST_METHOD"] != "POST":
        return reply("405 Method Not Allowed")
    if not TOKEN or not hmac.compare_digest(
            env.get("HTTP_AUTHORIZATION", "").encode(), ("Bearer " + TOKEN).encode()):
        return reply("401 Unauthorized")
    url = os.getenv("RITMO_URL", "")
    key = os.getenv("RITMO_ARQUEDY_KEY", "")
    if len(key) < 32 or urlsplit(url).scheme not in ("http", "https"):
        return reply("503 Service Unavailable")
    try:
        size = int(env.get("CONTENT_LENGTH") or 0)
        if not 1 <= size <= 256:
            return reply("413 Content Too Large")
        body = env["wsgi.input"].read(size)
        if len(body) != size:
            return reply("400 Bad Request")
        req = urllib.request.Request(url, data=body, headers={
            "Authorization": "Bearer " + key, "Content-Type": "text/plain",
            # O Cloudflare do Ritmo recusa o agente padrao do urllib (erro 1010).
            "User-Agent": "ArquedyGateway/1.0"})
        with urllib.request.build_opener(NoRedirect).open(req, timeout=4) as response:
            data = response.read(3585)
            if response.status == 200 and 0 < len(data) <= 3584:
                return reply("200 OK", data)
    except (OSError, ValueError):
        pass
    return reply("502 Bad Gateway")


from sources import CITY, load

PERIODS = {"weather": 900, "next": 21600, "results": 3600, "news": 1800}
RETRY = 300


class Cache:
    def __init__(self):
        self.lock = Lock()
        self.entries = {}
        self.failed = set()

    def refresh(self, name):
        try:
            value = load(name)
        except Exception as exc:
            logging.warning("%s: %s", name, type(exc).__name__)
            with self.lock:
                self.failed.add(name)
            return RETRY
        with self.lock:
            self.entries[name] = (time.monotonic(), value)
            self.failed.discard(name)
        return PERIODS[name]

    def loop(self, name):
        while True:
            time.sleep(self.refresh(name))

    def start(self):
        for name in PERIODS:
            Thread(target=self.loop, args=(name,), daemon=True).start()

    def snapshot(self):
        with self.lock:
            now = time.monotonic()
            result = dict.fromkeys(PERIODS)
            for name, (when, value) in self.entries.items():
                age = int(now - when)
                if age < 2 * PERIODS[name]:
                    result[name] = dict(value, age=age,
                                        stale=name in self.failed or age > PERIODS[name] + 30)
            return result


cache = Cache()
TOKEN = os.getenv("API_TOKEN", "")


def application(env, start_response):
    path = env["PATH_INFO"]
    if path == "/v1/ritmo/sincronizar":
        return fit(env, start_response)
    if path == "/v1/vida":
        return vida.application(env, start_response)
    if path == "/v1/agenda" or path.startswith("/v1/agenda/"):
        return agenda.application(env, start_response)
    status = "200 OK"
    if env["REQUEST_METHOD"] != "GET":
        status, data = "405 Method Not Allowed", {"error": "GET"}
    elif path not in ("/health", "/v1/resumo"):
        status, data = "404 Not Found", {"error": "path"}
    elif TOKEN and path != "/health" and not hmac.compare_digest(
            env.get("HTTP_AUTHORIZATION", "").encode(), ("Bearer " + TOKEN).encode()):
        status, data = "401 Unauthorized", {"error": "auth"}
    else:
        feeds = cache.snapshot()
        if not any(feeds.values()):
            status = "503 Service Unavailable"
        if path == "/health":
            data = {k: ("missing" if not v else "stale" if v["stale"] else "ok")
                    for k, v in feeds.items()}
        else:
            data = dict(v=1, ts=int(time.time()), city=CITY, **feeds)
    body = json.dumps(data, separators=(",", ":"), allow_nan=False).encode()
    if len(body) > 3072:
        status, body = "500 Internal Server Error", b'{"error":"size"}'
    start_response(status, [("Content-Type", "application/json"),
                            ("Content-Length", str(len(body))), ("Cache-Control", "no-store")])
    return [body]

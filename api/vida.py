"""Optional, single-owner companion service. No device identifiers derived from hardware."""
from contextlib import closing
import hmac
import json
import logging
import os
from pathlib import Path
import re
import sqlite3
import threading
import time
import unicodedata
import urllib.request

TOKEN = os.getenv("LIFE_TOKEN", "")
DB = os.getenv("LIFE_DB", "/data/vida.sqlite")
COLUMNS = ("pats", "focus", "tasks", "wins", *(f"h{i}" for i in range(6)))
FIELDS = ",".join(COLUMNS)
UPSERT = ("INSERT INTO daily VALUES (" + ",".join(["?"] * 12) + ") "
          "ON CONFLICT(pet,day) DO UPDATE SET " +
          ",".join(f"{c}=max({c},excluded.{c})" for c in COLUMNS))
signal_until = 0.0
cpu = -1


def enabled():
    return (bool(re.fullmatch("[a-zA-Z0-9]{32,128}", TOKEN)) and
            TOKEN not in (os.getenv("API_TOKEN"), os.getenv("AGENDA_TOKEN")))


def today():
    return int((time.time() - 10800) // 86400)


def connect():
    db = sqlite3.connect(DB, timeout=2)
    db.execute(f"CREATE TABLE IF NOT EXISTS daily(pet TEXT, day INTEGER, {FIELDS}, PRIMARY KEY(pet,day))")
    db.execute("CREATE TABLE IF NOT EXISTS letters(pet TEXT, day INTEGER, text TEXT, PRIMARY KEY(pet,day))")
    return db


def decode(raw, day):
    pet, *lines = raw.decode("ascii").splitlines()
    if not re.fullmatch("[0-9a-f]{8}", pet) or not 1 <= len(lines) <= 7:
        raise ValueError
    rows = []
    previous = day + 1
    for line in lines:
        if not re.fullmatch(r"[0-9]{1,5}( [0-9]{1,5}){10}", line):
            raise ValueError
        values = tuple(map(int, line.split()))
        if not day - 6 <= values[0] < previous or max(values[1:]) > 65535:
            raise ValueError
        previous = values[0]
        rows.append((pet, *values))
    if rows[0][1] != day:
        raise ValueError
    return pet, rows


def facts(db, pet, day):
    rows = db.execute(f"SELECT {FIELDS} FROM daily WHERE pet=? AND day BETWEEN ? AND ?",
                      (pet, day-7, day-1)).fetchall()
    if not rows:
        return None
    pats, focus, tasks, wins, *slots = map(sum, zip(*rows))
    peak = slots.index(max(slots))*4 if max(slots) >= 3 else None
    first, record, total = db.execute(
        "SELECT min(day),max(focus),sum(tasks) FROM daily WHERE pet=? AND day<?",
        (pet, day)).fetchone()
    return dict(carinhos=pats, focos=focus, tarefas=tasks, vitorias=wins, hora=peak,
                dias=day-first, recorde=record, total_tarefas=total)


def compose(stats):
    fallback = ("Nos ultimos 7 dias: {focos} focos, {tarefas} tarefas e {vitorias} vitorias."
                .format(**stats))
    if stats["hora"] is not None:
        fallback += " Que tal focar as %02dh?" % stats["hora"]
    if stats["dias"] in (7, 30, 100, 180) or stats["dias"] % 365 == 0:
        fallback = ("Ja sao {dias} dias de memoria e {total_tarefas} tarefas feitas. "
                    "Nosso recorde diario: {recorde} focos!").format(**stats)
    elif stats["dias"] > 7 and stats["dias"] % 4 == 0 and stats["recorde"]:
        fallback = "Seu recorde e de {recorde} focos em um dia. Hoje seguimos no seu ritmo.".format(**stats)
    url, model = os.getenv("LIFE_OLLAMA_URL", ""), os.getenv("LIFE_MODEL", "")
    if not url or not model:
        return fallback[:100]
    prompt = ("Escreva uma carta carinhosa de pet em portugues, ate 95 caracteres, sem emojis. "
              "Dias, recorde diario e total_tarefas sao historicos. Demais totais cobrem 7 dias. "
              "hora indica inicio da janela "
              "de 4 horas com mais focos concluidos. " + json.dumps(stats))
    data = json.dumps(dict(model=model, prompt=prompt, stream=False,
                           options=dict(num_predict=68))).encode()
    req = urllib.request.Request(url, data, {"Content-Type": "application/json"})
    try:
        with urllib.request.urlopen(req, timeout=20) as response:
            text = json.loads(response.read(16384))["response"]
        text = unicodedata.normalize("NFKD", text).encode("ascii", "ignore").decode()
        text = " ".join(text.split())
        if 10 <= len(text) <= 100 and text.isprintable() and "|" not in text:
            return text
    except (OSError, TypeError, ValueError, KeyError):
        logging.warning("Carta local usada. Modelo indisponivel.")
    return fallback[:100]


def consolidate(day):
    # Reserve each letter in a transaction before inference. No network call holds a DB lock.
    with closing(connect()) as db:
        pets = db.execute("SELECT DISTINCT pet FROM daily WHERE day BETWEEN ? AND ?", (day-7, day)).fetchall()
        for (pet,) in pets:
            stats = facts(db, pet, day)
            if not stats:
                continue
            with db:
                if not db.execute("INSERT OR IGNORE INTO letters VALUES(?,?,?)",
                                  (pet, day, "Nossa semana teve %d focos e %d tarefas!" %
                                   (stats["focos"], stats["tarefas"]))).rowcount:
                    continue
            letter = compose(stats)
            with db:
                db.execute("UPDATE letters SET text=? WHERE pet=? AND day=?", (letter, pet, day))


def application(env, start):
    def reply(status, data=b""):
        start(status, [("Content-Type", "text/plain"), ("Cache-Control", "no-store"),
                       ("Content-Length", str(len(data)))])
        return [data]

    if not enabled():
        return reply("404 Not Found")
    if not hmac.compare_digest(env.get("HTTP_AUTHORIZATION", "").encode(), ("Bearer "+TOKEN).encode()):
        return reply("401 Unauthorized")
    if env["REQUEST_METHOD"] != "POST":
        return reply("405 Method Not Allowed")
    day = today()
    try:
        size = int(env.get("CONTENT_LENGTH") or "0")
        if not 1 <= size <= 640:
            return reply("413 Payload Too Large")
        raw = env["wsgi.input"].read(size)
        if len(raw) != size:
            raise ValueError
        pet, rows = decode(raw, day)
    except ValueError:
        return reply("400 Bad Request")
    try:
        with closing(connect()) as db, db:
            db.executemany(UPSERT, rows)
            row = db.execute("SELECT text FROM letters WHERE pet=? AND day=?", (pet, day)).fetchone()
    except sqlite3.Error:
        return reply("503 Service Unavailable")
    alert = int(time.monotonic() < signal_until)
    return reply("200 OK", f"{day}|{cpu}|{alert}|{row[0] if row else ''}".encode("ascii"))


def sample():
    values = list(map(int, Path("/proc/stat").read_text().splitlines()[0].split()[1:9]))
    return sum(values), values[3]+values[4]


def monitor():
    global cpu
    last = None
    while True:
        try:
            total, idle = sample()
            if last and total > last[0]:
                cpu = max(0, min(100, round(100*(1-(idle-last[1])/(total-last[0])))))
            last = total, idle
        except (OSError, IndexError, ValueError):
            cpu = -1
        time.sleep(30)


def nightly():
    while True:
        try:
            consolidate(today())
        except (OSError, sqlite3.Error):
            logging.warning("Consolidacao adiada")
        time.sleep(300)


def mqtt_loop():
    import paho.mqtt.client as mqtt
    topic = os.getenv("LIFE_MQTT_TOPIC", "arquedy/alerta")
    if not topic or "+" in topic or "#" in topic:
        logging.warning("Use um topico MQTT especifico")
        return

    def connected(client, userdata, flags, reason, properties):
        if not reason.is_failure:
            client.subscribe(topic, qos=1)

    def receive(client, userdata, message):
        global signal_until
        if message.topic == topic and not message.retain and message.payload in (b"0", b"1"):
            signal_until = time.monotonic()+900 if message.payload == b"1" else 0

    client = mqtt.Client(mqtt.CallbackAPIVersion.VERSION2)
    client.on_connect, client.on_message = connected, receive
    client.tls_set()
    if os.getenv("LIFE_MQTT_USER"):
        client.username_pw_set(os.environ["LIFE_MQTT_USER"], os.getenv("LIFE_MQTT_PASSWORD"))
    client.connect_async(os.environ["LIFE_MQTT_HOST"], 8883)
    client.loop_forever(retry_first_connection=True)


def start():
    if enabled():
        for job in (nightly, monitor, mqtt_loop if os.getenv("LIFE_MQTT_HOST") else None):
            if job:
                threading.Thread(target=job, daemon=True).start()

"""Optional single-device agenda. Never reuse the public feed token."""
from contextlib import closing
import datetime as dt
import hmac
import json
import os
from pathlib import Path
import sqlite3
import time
import unicodedata

DB = os.getenv("AGENDA_DB", "/data/agenda.sqlite")
TOKEN = os.getenv("AGENDA_TOKEN", "")
ZONE = dt.timezone(dt.timedelta(hours=-3))


def title(value):
    clean = unicodedata.normalize("NFKD", value).encode("ascii", "ignore").decode().strip()
    if not 1 <= len(clean) <= 40 or not clean.isprintable() or any(c in clean for c in '<>"\\'):
        raise ValueError
    return clean


def number(value, maximum):
    if type(value) != int or not 0 <= value <= maximum:
        raise ValueError
    return value


def handle(db, op, raw):
    db.executescript("""
        CREATE TABLE IF NOT EXISTS queue(id INTEGER PRIMARY KEY AUTOINCREMENT, task TEXT);
        CREATE TABLE IF NOT EXISTS done(stamp INTEGER, title TEXT, PRIMARY KEY(stamp,title));
        CREATE TABLE IF NOT EXISTS snapshot(id INTEGER PRIMARY KEY, stamp INTEGER, tasks TEXT);
    """)
    db.execute("BEGIN IMMEDIATE")
    if op == 'sync':
        lines = raw.decode('ascii').splitlines()
        ack = number(int(lines[0]), 4294967295)
        active = []
        if len(lines) > 23:
            raise ValueError
        for line in lines[1:]:
            kind, timestamp, name = line.split('|', 2)
            entry = (number(int(timestamp), 4294967295), title(name))
            if kind == 'D':
                db.execute('INSERT OR IGNORE INTO done VALUES(?,?)', entry)
            elif kind == 'A':
                active.append(entry)
            else:
                raise ValueError
        db.execute('REPLACE INTO snapshot VALUES(1,?,?)', (int(time.time()), json.dumps(active)))
        db.execute('DELETE FROM queue WHERE id<=?', (ack,))
        row = db.execute('SELECT id,task FROM queue ORDER BY id LIMIT 1').fetchone()
        return ('%d|%s' % row if row else '0').encode()
    data = json.loads(raw)
    if not isinstance(data, dict):
        raise ValueError
    if op == 'add':
        stamp = dt.datetime.strptime(data['when'], '%Y-%m-%dT%H:%M').replace(tzinfo=ZONE)
        if stamp.timestamp() <= time.time() or stamp.year > 2099:
            raise ValueError
        if db.execute('SELECT count(*) FROM queue').fetchone()[0] >= 256:
            raise ValueError
        values = (int(stamp.timestamp()), number(data['tune'],2), number(data['priority'],2),
                  number(data['days'],127), number(data['lead'],120), title(data['title']))
        db.execute('INSERT INTO queue(task) VALUES(?)', ('|'.join(map(str, values)),))
    snap = db.execute('SELECT stamp,tasks FROM snapshot WHERE id=1').fetchone()
    offset = number(data.get('offset', 0), 10000000)
    result = dict(last=snap[0] if snap else 0, active=json.loads(snap[1]) if snap else [],
                  queue=[row[0].split('|',5) for row in db.execute('SELECT task FROM queue ORDER BY id')],
                  done=list(db.execute('SELECT * FROM done ORDER BY stamp DESC LIMIT 50 OFFSET ?', (offset,))))
    return json.dumps(result).encode()


def application(env, start):
    def send(status, body, mime='text/plain'):
        start(status, [('Content-Type', mime+'; charset=utf-8'), ('Cache-Control','no-store'),
                       ('Content-Length', str(len(body))), ('X-Content-Type-Options','nosniff'),
                       ('X-Frame-Options','DENY')])
        return [body]
    if len(TOKEN) < 32:
        return send('404 Not Found', b'disabled')
    op = env['PATH_INFO'].rsplit('/', 1)[-1]
    if op == 'agenda' and env['REQUEST_METHOD'] == 'GET':
        return send('200 OK', Path(__file__).with_name('agenda.html').read_bytes(), 'text/html')
    if op not in ('sync','add','list') or env['REQUEST_METHOD'] != 'POST':
        return send('404 Not Found', b'path')
    if not hmac.compare_digest(env.get('HTTP_AUTHORIZATION','').encode(), ('Bearer '+TOKEN).encode()):
        return send('401 Unauthorized', b'Token invalido')
    try:
        length = int(env.get('CONTENT_LENGTH') or 0)
        if not 0 < length <= 4096:
            raise ValueError
        raw = env['wsgi.input'].read(length)
        with closing(sqlite3.connect(DB, timeout=3)) as db, db:
            body = handle(db, op, raw)
    except (IndexError, TypeError, ValueError, KeyError, OverflowError, RecursionError):
        return send('400 Bad Request', b'Confira data, titulo e limite da fila')
    except sqlite3.Error:
        return send('503 Service Unavailable', b'Banco indisponivel')
    return send('200 OK', body, 'text/plain' if op=='sync' else 'application/json')

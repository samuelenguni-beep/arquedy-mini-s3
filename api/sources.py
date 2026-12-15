"""Only fixed upstream services. All cards fit the display's ASCII font."""
from datetime import datetime, timedelta, timezone
from html import unescape
import json
import math
import os
import re
import unicodedata
from urllib.parse import urlencode
from urllib.request import Request, urlopen
from xml.etree import ElementTree as ET

BR = timezone(timedelta(hours=-3))
ESPN = "https://site.api.espn.com/apis/site/v2/sports/soccer/all/teams/2026/schedule?lang=pt&region=br"
G1 = "https://g1.globo.com/rss/g1/"
LIMIT = 2_000_000


def clean(value, limit):
    text = unescape(re.sub(r"<[^>]*>", " ", value))
    text = unicodedata.normalize("NFKD", text).encode("ascii", "ignore").decode()
    return " ".join(text.split())[:limit]


CITY = clean(os.getenv("CITY", "Monte Mor"), 16)
LAT = float(os.getenv("LAT", "-22.95"))
LON = float(os.getenv("LON", "-47.31"))
if not CITY or not (-90 <= LAT <= 90 and -180 <= LON <= 180):
    raise ValueError("Confira CITY, LAT e LON")
WEATHER = "https://api.open-meteo.com/v1/forecast?" + urlencode({
    "latitude": LAT, "longitude": LON, "current": "temperature_2m,weather_code",
    "hourly": "precipitation_probability,precipitation,temperature_2m",
    "forecast_hours": 6, "timezone": "America/Sao_Paulo",
}, safe=",")


def fetch(url):
    request = Request(url, headers={"User-Agent": "ArquedyMini/1.0"})
    with urlopen(request, timeout=12) as response:
        data = response.read(LIMIT + 1)
        if len(data) > LIMIT or not response.url.startswith("https://"):
            raise ValueError("Resposta externa invalida")
        return data


def sky(code):
    if code == 0:
        return "Ceu limpo"
    if code in (1, 2, 3):
        return "Nublado" if code == 3 else "Sol e nuvens"
    if code in (45, 48):
        return "Neblina"
    if 51 <= code <= 57:
        return "Garoa"
    if code in (71, 73, 75, 77, 85, 86):
        return "Neve"
    if 61 <= code <= 67 or 80 <= code <= 82:
        return "Chuva"
    return "Temporal" if code >= 95 else "Variavel"


def weather(data):
    current, h = data["current"], data["hourly"]
    temp = current["temperature_2m"]
    if not math.isfinite(temp) or abs(temp) > 100:
        raise ValueError("Temperatura invalida")
    cards = []
    for i in (1, 3, 5):
        hour = datetime.fromisoformat(h["time"][i]).strftime("%H:%M")
        prob, mm = h["precipitation_probability"][i], h["precipitation"][i]
        if not (0 <= prob <= 100 and 0 <= mm <= 1000 and abs(h["temperature_2m"][i]) <= 100):
            raise ValueError("Previsao invalida")
        if i == 1:
            rain = prob >= 60 or mm >= 0.2
            cards.append([f"{temp:.1f} C  {sky(current['weather_code'])}",
                          f"Ate {hour}: {prob}%  {mm:.1f}mm"])
        cards.append([f"{hour}   {h['temperature_2m'][i]:.1f} C", f"Chuva {prob}%  {mm:.1f}mm"])
    return {"cards": cards, "rain": rain}


def games(data, upcoming, now):
    matches = []
    for event in data["events"]:
        game = event["competitions"][0]
        status = game["status"]["type"]
        date = datetime.fromisoformat(event["date"]).astimezone(BR)
        if upcoming:
            if status["state"] != "pre" or date < now:
                continue
        elif not status["completed"] or date > now:
            continue
        teams = {team["homeAway"]: team for team in game["competitors"]}
        if not any(str(t["id"]) == "2026" for t in teams.values()):
            continue
        home, away = teams["home"], teams["away"]
        middle = "x" if upcoming else home["score"]["displayValue"] + "-" + away["score"]["displayValue"]
        title = f"{home['team']['abbreviation']} {middle} {away['team']['abbreviation']}"
        when = date.strftime("%d/%m/%Y %H:%M" if event.get("timeValid", True) else "%d/%m/%Y a definir")
        matches.append((date, [clean(title, 28), clean(when + " " + event["league"]["name"], 64)]))
    matches.sort(key=lambda pair: pair[0], reverse=not upcoming)
    return {"cards": [card for _, card in matches[:3]]}


def news(raw):
    cards = []
    for item in ET.fromstring(raw).findall("./channel/item"):
        title = clean(item.findtext("title") or "", 100)
        body = item.findtext("{http://www.w3.org/2005/Atom}subtitle") or item.findtext("description")
        if title:
            cards.append([title, clean(body or "", 130)])
        if len(cards) == 4:
            break
    if not cards:
        raise ValueError("RSS vazio")
    return {"cards": cards}


def load(name):
    if name == "weather":
        return weather(json.loads(fetch(WEATHER)))
    if name == "news":
        return news(fetch(G1))
    now = datetime.now(BR)
    if name == "next":
        return games(json.loads(fetch(ESPN + "&fixture=true")), True, now)
    for year in (now.year, now.year - 1):
        result = games(json.loads(fetch(ESPN + f"&season={year}")), False, now)
        if result["cards"]:
            break
    return result

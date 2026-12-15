import json
import unittest
from datetime import datetime
from unittest.mock import patch

import service
import sources


class Contract(unittest.TestCase):
    def setUp(self):
        self.cache = service.Cache()
        self.enterContext(patch.object(service, "cache", self.cache))
        self.enterContext(patch.object(service, "TOKEN", ""))

    def request(self, path="/v1/resumo", token="", method="GET"):
        response = []
        env = {"PATH_INFO": path, "HTTP_AUTHORIZATION": token, "REQUEST_METHOD": method}
        body, = service.application(env, lambda status, headers: response.append(status[:3]))
        self.assertLessEqual(len(body), 3072)
        return int(response[0]), json.loads(body)

    def test_weather(self):
        h = {"time": [f"2026-02-01T0{i}:00" for i in range(6)],
             "precipitation_probability": [0, 60, 0, 0, 0, 0],
             "precipitation": [0]*6, "temperature_2m": [21]*6}
        data = {"current": {"temperature_2m": 22, "weather_code": 0}, "hourly": h}
        result = sources.weather(data)
        self.assertTrue(result["rain"])
        self.assertEqual(result["cards"][0][0], "22.0 C  Ceu limpo")
        self.assertEqual(len(result["cards"]), 4)
        h["precipitation_probability"][1] = 59
        self.assertFalse(sources.weather(data)["rain"])

    def test_rss(self):
        raw = b'<rss><channel><item><title>S&#227;o</title><description>&lt;b&gt;Oi&lt;/b&gt;</description></item></channel></rss>'
        self.assertEqual(sources.news(raw)["cards"], [["Sao", "Oi"]])
        with self.assertRaises(ValueError):
            sources.news(b"<rss/>")

    def test_matches(self):
        def event(day, done=False):
            teams = [{"id": i, "homeAway": side, "team": {"abbreviation": name},
                      "score": {"displayValue": score}}
                     for i, side, name, score in [(1, "away", "COR", "0"), (2026, "home", "SAO", "2")]]
            state = {"completed": done, "state": "post" if done else "pre"}
            return {"date": f"2026-01-0{day}T01:00Z", "league": {"name": "Teste"},
                    "competitions": [{"status": {"type": state}, "competitors": teams}]}
        now = datetime(2026, 1, 5, tzinfo=sources.BR)
        data = {"events": [event(9), event(2, True), event(1), event(4, True), event(7)]}
        self.assertEqual(sources.games(data, True, now)["cards"][0], ["SAO x COR", "06/01/2026 22:00 Teste"])
        self.assertEqual(sources.games(data, False, now)["cards"][0], ["SAO 2-0 COR", "03/01/2026 22:00 Teste"])

    def test_routes(self):
        self.assertEqual(self.request()[0], 503)
        self.assertEqual(self.request("/unknown")[0], 404)
        self.assertEqual(self.request(method="POST")[0], 405)
        with patch.object(service, "TOKEN", "example"):
            self.assertEqual(self.request()[0], 401)
            self.assertEqual(self.request(token="Bearer example")[0], 503)

    @patch("service.load")
    @patch("service.time.monotonic")
    def test_partial_failure_and_expiry(self, clock, load):
        clock.return_value = 10
        load.return_value = {"cards": [["Title", "Detail"]]}
        self.cache.refresh("news")
        self.cache.refresh("results")
        clock.return_value = 1811
        load.side_effect = TimeoutError
        self.assertEqual(self.cache.refresh("news"), 300)
        status, data = self.request()
        self.assertEqual(status, 200)
        self.assertTrue(data["news"]["stale"])
        self.assertEqual(data["news"]["age"], 1801)
        self.assertIsNone(data["weather"])
        self.assertFalse(data["results"]["stale"])
        clock.return_value = 3610
        self.assertIsNone(self.request()[1]["news"])
        self.assertEqual(self.request("/health")[1]["news"], "missing")
        self.assertEqual(load.call_count, 3)


if __name__ == "__main__":
    unittest.main()

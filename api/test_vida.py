from concurrent.futures import ThreadPoolExecutor
from io import BytesIO
import os
import tempfile
import unittest
from unittest.mock import patch
from contextlib import closing
import service
import vida


class TestVida(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        config = patch.multiple(vida, DB=tmp.name+"/db", TOKEN="b"*64,
                                today=lambda: 20102, cpu=54, signal_until=0)
        config.start()
        self.addCleanup(config.stop)
        self.data = b"1234abcd\n20102 1 0 1 0 0 0 0 0 0 0\n20101 0 5 0 0 0 0 0 0 0 5\n"

    def request(self, data=None, token="b"*64):
        data = self.data if data is None else data
        status = []
        env = dict(PATH_INFO="/v1/vida", REQUEST_METHOD="POST",
                   HTTP_AUTHORIZATION="Bearer "+token, CONTENT_LENGTH=str(len(data)))
        env["wsgi.input"] = BytesIO(data)
        body = b"".join(service.application(env, lambda code, headers: status.append(code)))
        return int(status[0][:3]), body

    def test_boundaries(self):
        with patch.object(vida, "TOKEN", ""):
            self.assertEqual(self.request()[0], 404)
        self.assertEqual(self.request(token="bad")[0], 401)
        self.assertEqual(self.request(b"x"*641)[0], 413)
        for raw in (b"x", b"\xff", self.data.replace(b"20102", b"20101"),
                    self.data.replace(b"20101", b"20001"), self.data.replace(b" 5 ", b" 99999 ")):
            self.assertEqual(self.request(raw)[0], 400)

    def test_parallel_retry_and_daily_letter(self):
        with ThreadPoolExecutor(4) as pool:
            for status, body in pool.map(self.request, [self.data]*8):
                self.assertEqual((status, body), (200, b"20102|54|0|"))
        self.request(self.data.replace(b" 5 ", b" 1 "))
        with closing(vida.connect()) as db:
            self.assertEqual(db.execute("SELECT count(*),sum(focus) FROM daily").fetchone(), (2,5))
        with patch.object(vida, "compose", return_value="Boa tarde") as model:
            vida.consolidate(20102)
            vida.consolidate(20102)
            model.assert_called_once()
            self.assertEqual(model.call_args.args[0]["hora"], 20)
        self.assertEqual(self.request()[1], b"20102|54|0|Boa tarde")
        self.assertEqual(self.request(self.data.replace(b"1234abcd",b"1234abce"))[1], b"20102|54|0|")

    def test_ollama_fallback(self):
        with patch.dict(os.environ, LIFE_OLLAMA_URL="http://ollama/api/generate", LIFE_MODEL="test"):
            with patch("urllib.request.urlopen",side_effect=TimeoutError):
                self.request()
                vida.consolidate(20102)
                self.assertIn(b"5 focos", self.request()[1])

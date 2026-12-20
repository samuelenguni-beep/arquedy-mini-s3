import io
import unittest
from unittest.mock import patch
import service


class FitBridge(unittest.TestCase):
    def call(self, auth="Bearer test", payload=b"x|sync", method="POST"):
        statuses = []
        env = {"PATH_INFO": "/v1/ritmo/sincronizar", "REQUEST_METHOD": method,
               "HTTP_AUTHORIZATION": auth, "CONTENT_LENGTH": str(len(payload)),
               "wsgi.input": io.BytesIO(payload)}
        with patch.object(service, "TOKEN", "test"):
            result = service.application(env, lambda status, headers: statuses.append(status))
        return statuses[0][:3], result[0]

    def test_gateway(self):
        with patch.dict(service.os.environ, RITMO_URL="http://ritmo:3012/api/arquedy",
                        RITMO_ARQUEDY_KEY="x"*40), patch("urllib.request.build_opener") as build:
            self.assertEqual(self.call(auth="")[0], "401")
            self.assertEqual(self.call(method="GET")[0], "405")
            self.assertEqual(self.call(payload=b"x"*257)[0], "413")
            build.assert_not_called()
            upstream = build.return_value.open
            result = upstream.return_value.__enter__.return_value
            result.status = 200
            result.read.return_value = b"ok"
            self.assertEqual(self.call(), ("200", b"ok"))
            request = upstream.call_args.args[0]
            self.assertEqual(request.get_header("Authorization"), "Bearer "+"x"*40)
            self.assertEqual(request.data, b"x|sync")
            self.assertEqual(request.get_header("User-agent"), "ArquedyGateway/1.0")
            result.read.return_value = b"x"*3585
            self.assertEqual(self.call()[0], "502")
            upstream.side_effect = TimeoutError()
            self.assertEqual(self.call()[0], "502")

import io
import json
import tempfile
import unittest
from unittest.mock import patch
import agenda
import service


class Agenda(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        cfg = patch.multiple(agenda, DB=self.tmp.name+'/test.db', TOKEN='a'*64)
        cfg.start()
        self.addCleanup(cfg.stop)

    def call(self, op, data, expected=200, token='a'*64):
        raw = data if isinstance(data, bytes) else json.dumps(data).encode()
        env = dict(PATH_INFO='/v1/agenda/'+op, REQUEST_METHOD='POST',
                   HTTP_AUTHORIZATION='Bearer '+token, CONTENT_LENGTH=str(len(raw)))
        env['wsgi.input'] = io.BytesIO(raw)
        status = []
        body = service.application(env, lambda s, h: status.append(s))[0]
        self.assertEqual(int(status[0][:3]), expected)
        return body if op == 'sync' or expected != 200 else json.loads(body)

    def test_retry_and_ack(self):
        item = dict(title='Revisão | motor', when='2098-11-02T10:30', days=62,
                    tune=0, priority=2, lead=20)
        self.call('add', item, 401, token='')
        self.call('add', dict(item, days=128), 400)
        self.call('add', dict(item, when='2021-01-01T08:00'), 400)
        self.call('add', item)
        row = self.call('sync', b'0')
        self.assertEqual(row, self.call('sync', b'0'))
        self.assertTrue(row.endswith(b'|0|2|62|20|Revisao | motor'))
        snap = b'1\nD|1800000000|Ler\nA|1800000123|Teste\n'
        self.assertEqual(self.call('sync', snap), b'0')
        self.call('sync', snap)
        r = self.call('list', {})
        self.assertFalse(r['queue'])
        self.assertEqual(r['done'], [[1800000000,'Ler']])
        self.assertEqual(r['active'], [[1800000123,'Teste']])

    def test_closed_by_default(self):
        with patch.object(agenda, 'TOKEN', ''):
            self.call('list', {}, 404, token='')

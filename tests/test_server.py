import concurrent.futures
import http.client
import socket
import subprocess
import time
import unittest
import sys
binary = sys.argv.pop(1) if len(sys.argv)>1 else './build/minihttp'
class ServerTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        with socket.socket() as s:
            s.bind(('127.0.0.1',0)); cls.port=s.getsockname()[1]
        cls.proc=subprocess.Popen([binary,str(cls.port)])
        for _ in range(100):
            try:
                with socket.create_connection(('127.0.0.1',cls.port),.1): pass
                return
            except OSError: time.sleep(.03)
        cls.proc.terminate(); cls.proc.wait(); raise RuntimeError('Server failed to start')
    @classmethod
    def tearDownClass(cls):
        cls.proc.terminate(); cls.proc.wait(timeout=5)
    def request(self,path,method='GET'):
        c=http.client.HTTPConnection('127.0.0.1',self.port,timeout=5)
        try:
            c.request(method,path); r=c.getresponse(); return r.status,r.read()
        finally: c.close()
    def test_page(self): self.assertIn(b'MiniHTTP',self.request('/')[1])
    def test_health(self): self.assertEqual(self.request('/health'),(200,b'{"status":"ok"}'))
    def test_head(self): self.assertEqual(self.request('/','HEAD'),(200,b''))
    def test_missing(self): self.assertEqual(self.request('/missing')[0],404)
    def test_method(self): self.assertEqual(self.request('/','POST')[0],405)
    def test_traversal(self): self.assertEqual(self.request('/../src/server.c')[0],404)
    def test_parallel(self):
        with concurrent.futures.ThreadPoolExecutor(max_workers=8) as pool:
            self.assertTrue(all(x[0]==200 for x in pool.map(self.request,['/health']*40)))
if __name__=='__main__': unittest.main()

"""Initial-connect regression tests; no sockets or guest processes."""
import errno,json,tempfile,unittest
from pathlib import Path
from types import SimpleNamespace
from scripts.host_startup import announced_port,connect_owned

class HostStartupTests(unittest.TestCase):
 def test_partial_port_never_announced(self):
  self.assertIsNone(announced_port('PCE_DEV_PORT=6064'))
  self.assertIsNone(announced_port('PCE_DEV_PORT=60647'))
  self.assertEqual(announced_port('PCE_DEV_PORT=60647\n'),60647)
  self.assertEqual(announced_port('message\r\nPCE_DEV_PORT=60647\r\n'),60647)
 def test_anchored_line_only(self):
  self.assertIsNone(announced_port('prefix PCE_DEV_PORT=60647\n'))
  self.assertIsNone(announced_port('PCE_DEV_PORT=60647trailing\n'))
 def test_invalid_and_duplicate_ports_refused(self):
  for text in ('PCE_DEV_PORT=0\n','PCE_DEV_PORT=65536\n','PCE_DEV_PORT=1\nPCE_DEV_PORT=1\n'):
   with self.subTest(text=text),self.assertRaises(ValueError):announced_port(text)
 def refused(self,path,port,extra=False):
  rows=[dict(event='session',port=port)]
  if extra:rows.append(dict(event='request',request_id=1))
  rows.append(dict(event='failure',phase='connect',request_id=0,partial_base64=''))
  path.write_text('\n'.join(json.dumps(r) for r in rows))
  return ConnectionRefusedError(errno.ECONNREFUSED,'refused')
 def test_refused_retries_same_process_port_before_commands(self):
  calls=[];record={};client=object()
  with tempfile.TemporaryDirectory() as d:
   path=Path(d)/'wire.jsonl'
   def factory(port,journal):
    calls.append(port)
    if len(calls)==1:raise self.refused(journal,port)
    journal.write_text('connected');return client
   got=connect_owned(factory,SimpleNamespace(poll=lambda:None),60647,path,record,sleep=lambda _:None)
   self.assertIs(got,client);self.assertEqual(calls,[60647,60647]);self.assertTrue((Path(d)/'connect-refused-00.jsonl').exists())
   self.assertEqual(record['connection_admission']['guest_commands_sent'],0)
 def test_dead_host_never_connected(self):
  with tempfile.TemporaryDirectory() as d:
   calls=[]
   with self.assertRaises(ValueError):connect_owned(lambda *a,**k:calls.append(a),SimpleNamespace(poll=lambda:1),1234,Path(d)/'wire.jsonl',{})
   self.assertEqual(calls,[])
 def test_host_dies_on_refusal_no_retry(self):
  with tempfile.TemporaryDirectory() as d:
   calls=[];alive=[True]
   def factory(port,journal):
    calls.append(port);alive[0]=False;raise self.refused(journal,port)
   with self.assertRaises(ValueError):connect_owned(factory,SimpleNamespace(poll=lambda:None if alive[0] else 1),1234,Path(d)/'wire.jsonl',{})
   self.assertEqual(len(calls),1)
 def test_attempt_limit(self):
  with tempfile.TemporaryDirectory() as d:
   calls=[]
   def factory(port,journal):calls.append(port);raise self.refused(journal,port)
   with self.assertRaises(ConnectionRefusedError):connect_owned(factory,SimpleNamespace(poll=lambda:None),1234,Path(d)/'wire.jsonl',{},attempt_limit=2,sleep=lambda _:None)
   self.assertEqual(len(calls),2)
 def test_deadline(self):
  with tempfile.TemporaryDirectory() as d:
   calls=[];now=[0.]
   def factory(port,journal):calls.append(port);raise self.refused(journal,port)
   def sleep(n):now[0]+=n
   with self.assertRaises((ConnectionRefusedError,ValueError)):connect_owned(factory,SimpleNamespace(poll=lambda:None),1234,Path(d)/'wire.jsonl',{},seconds=.25,clock=lambda:now[0],sleep=sleep)
   self.assertLessEqual(len(calls),4)
 def test_non_refusal_not_retried(self):
  with tempfile.TemporaryDirectory() as d:
   calls=[]
   def factory(*a,**k):calls.append(a);raise TimeoutError('not a refusal')
   with self.assertRaises(TimeoutError):connect_owned(factory,SimpleNamespace(poll=lambda:None),1234,Path(d)/'wire.jsonl',{})
   self.assertEqual(len(calls),1)
 def test_any_request_in_failed_constructor_blocks_retry(self):
  with tempfile.TemporaryDirectory() as d:
   calls=[]
   def factory(port,journal):calls.append(port);raise self.refused(journal,port,extra=True)
   with self.assertRaises(ValueError):connect_owned(factory,SimpleNamespace(poll=lambda:None),1234,Path(d)/'wire.jsonl',{})
   self.assertEqual(len(calls),1)
 def test_command_failure_after_connect_never_reenters_admission(self):
  calls=[]
  def failed_call(*a):raise ConnectionRefusedError(errno.ECONNREFUSED,'after command')
  def factory(*a,**k):calls.append(a);return SimpleNamespace(call=failed_call)
  with tempfile.TemporaryDirectory() as d:
   client=connect_owned(factory,SimpleNamespace(poll=lambda:None),1234,Path(d)/'wire.jsonl',{})
   with self.assertRaises(ConnectionRefusedError):client.call('status')
   self.assertEqual(len(calls),1)
if __name__=='__main__':unittest.main()

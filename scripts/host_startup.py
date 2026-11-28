"""Pre-command connection admission only: complete port line and bounded refusal retry."""
import errno,json,re,time

def require(v,m):
 if not v:raise ValueError(m)

def announced_port(text):
 matches=re.findall(r'^PCE_DEV_PORT=([0-9]+)\r?\n',text,re.MULTILINE)
 if not matches:return None
 require(len(matches)==1,'Ambiguous complete port announcements')
 port=int(matches[0]);require(1<=port<=65535,'Invalid announced port')
 return port

def connect_owned(factory,process,port,journal,record,*,seconds=5,attempt_limit=51,clock=time.monotonic,sleep=time.sleep):
 require(1<=port<=65535 and 0<seconds<=10 and 1<=attempt_limit<=101,'Invalid connection bounds')
 start=clock();attempts=record.setdefault('connect_attempts',[])
 for index in range(attempt_limit):
  require(process.poll() is None,'Owned host exited before connection')
  require(index==0 or clock()-start<seconds,'Refused-connection deadline exhausted')
  attempt=dict(index=index,port=port,elapsed_before=clock()-start,guest_commands_sent=0)
  try:
   client=factory(port,journal=journal)
  except ConnectionRefusedError as error:
   # DevClient constructor closes the journal before raising. Never retry
   # journal/protocol/request failures, only an actual pre-command refusal.
   require(error.errno in (errno.ECONNREFUSED,10061) or getattr(error,'winerror',None)==10061,'Unexpected refused error code')
   rows=[json.loads(line) for line in journal.read_text().splitlines()]
   require(len(rows)==2 and rows[0].get('event')=='session' and rows[0].get('port')==port and rows[1].get('event')=='failure' and rows[1].get('phase')=='connect' and rows[1].get('request_id')==0 and rows[1].get('partial_base64')=='','Refusal journal is not connect-only')
   retained=journal.with_name(f'connect-refused-{index:02d}.jsonl');require(not retained.exists(),'Refusal evidence already exists');journal.rename(retained)
   attempt.update(connected=False,error=repr(error),journal=str(retained),elapsed_after=clock()-start);attempts.append(attempt)
   require(process.poll() is None,'Owned host exited after refused connection')
   if index+1==attempt_limit or clock()-start>=seconds:raise
   sleep(min(.1,max(0,seconds-(clock()-start))));continue
  # This helper returns before ANY call/status/guest command. Callers do not
  # re-enter it after a command failure; the first status must prove fresh origin.
  if process.poll() is not None:client.close();raise ValueError('Owned host exited after connect')
  attempt.update(connected=True,journal=str(journal),elapsed_after=clock()-start);attempts.append(attempt)
  record['connection_admission']=dict(passed=True,port=port,elapsed=clock()-start,guest_commands_sent=0)
  return client
 raise ValueError('Connection attempt limit exhausted')

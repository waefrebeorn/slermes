'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/run.py'
    PY_FN='_start_cron_ticker'
    C_FN='cc1015_start_cron_ticker_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, sys as _sys, threading as _th
        _fake=_types.ModuleType('cron.scheduler_provider')
        _fake.InProcessCronScheduler=lambda: _types.SimpleNamespace(start=lambda *a,**k: None)
        _saved=_sys.modules.get('cron.scheduler_provider')
        _sys.modules['cron.scheduler_provider']=_fake
        try:
            _r=mod._start_cron_ticker(_th.Event())
            return str(_r)
        finally:
            if _saved is None: _sys.modules.pop('cron.scheduler_provider',None)
            else: _sys.modules['cron.scheduler_provider']=_saved

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run

'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='cron/scheduler.py'
    PY_FN='_cron_interval_minutes'
    C_FN='cc1122_init_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import warnings as _w
        _w.filterwarnings('ignore')
        try:
            _r=__import__('cron.scheduler_provider',fromlist=['InProcessCronScheduler']).InProcessCronScheduler()
            return type(_r).__name__
        except Exception as _e:
            return 'ERROR:'+type(_e).__name__

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run

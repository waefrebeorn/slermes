'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='cron/scheduler.py'
    PY_FN='_summarize_cron_failure_for_delivery'
    C_FN='cc1124_summarize_cron_failure_for_delivery_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import warnings as _w
        _w.filterwarnings('ignore')
        import cron.scheduler_failure_copy as _fc
        _fc.display_hermes_home=lambda: '~/x_home'
        try:
            _r=mod._summarize_cron_failure_for_delivery({},'e1')
            return str(_r)
        except Exception as _e:
            return 'ERROR:'+type(_e).__name__

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run

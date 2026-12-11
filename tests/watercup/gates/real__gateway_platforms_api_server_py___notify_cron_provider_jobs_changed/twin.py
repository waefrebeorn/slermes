'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/platforms/api_server.py'
    PY_FN='_notify_cron_provider_jobs_changed'
    C_FN='cc686_notify_cron_provider_jobs_changed_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, sys as _sys
        _cap={'n':0}
        def _notify(): _cap['n']+=1
        _fake=_types.ModuleType('cron.scheduler'); _fake._notify_provider_jobs_changed=_notify
        _saved=_sys.modules.get('cron.scheduler'); _sys.modules['cron.scheduler']=_fake
        try:
            mod._notify_cron_provider_jobs_changed()
            return str(_cap['n'])
        finally:
            if _saved is None: _sys.modules.pop('cron.scheduler',None)
            else: _sys.modules['cron.scheduler']=_saved

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run

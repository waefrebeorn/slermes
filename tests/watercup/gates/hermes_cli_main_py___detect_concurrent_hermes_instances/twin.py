'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/dashboard_procs.py'
    PY_FN='_detect_concurrent_hermes_instances'
    C_FN='cc482_detect_concurrent_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import pathlib as _pl
        _hou=__import__('hermes_cli._old_updater',fromlist=['stop_historical_updater'])
        _o1=getattr(_hou,'stop_historical_updater',None)
        _seen=[]
        def _fake(hook):
            _seen.append(hook)
            if fx.get('hook_raises'): raise RuntimeError('hook')
        _hou.stop_historical_updater=_fake
        try:
            mod._detect_concurrent_hermes_instances(_pl.Path('C:/scripts'))
            _r='hooks:'+(_seen[0] if _seen else '')
        except Exception as _e:
            _r=f'raised:{type(_e).__name__}:{_e}'
        finally:
            if _o1 is not None: _hou.stop_historical_updater=_o1
        return _r

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run

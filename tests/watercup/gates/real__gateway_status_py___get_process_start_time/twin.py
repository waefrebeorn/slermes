'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/status.py'
    PY_FN='_get_process_start_time'
    C_FN='cc458_get_start_time_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import sys as _sys, types as _types
        _gl=mod._get_process_start_time.__globals__
        _o1=_gl.get('process_start_time_stdlib')
        if _o1 is not None: _gl['process_start_time_stdlib']=lambda pid: fx.get('ticks')
        _fake=_types.ModuleType('psutil')
        class _Proc:
            def __init__(self,pid): pass
            def create_time(self):
                if fx.get('raises'): raise RuntimeError('x')
                return fx.get('create_time')
        _fake.Process=_Proc
        _saved=_sys.modules.get('psutil'); _sys.modules['psutil']=_fake
        try:
            _r=mod._get_process_start_time(4242); return str(_r) if _r is not None else 'None'
        except Exception:
            return 'None'
        finally:
            if _o1 is not None: _gl['process_start_time_stdlib']=_o1
            if _saved is None: _sys.modules.pop('psutil',None)
            else: _sys.modules['psutil']=_saved

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run

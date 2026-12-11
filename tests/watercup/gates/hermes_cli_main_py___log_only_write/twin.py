'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/update_cmd.py'
    PY_FN='_log_only_write'
    C_FN='cc486_log_only_write_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import sys as _sys, types as _types
        _cap={'written':False}
        class _Log:
            def write(self,s):
                if fx.get('write_raises'): raise RuntimeError('x')
                _cap['written']=True
            def flush(self): pass
        _fake_stdout=_types.SimpleNamespace(_log=_Log() if fx.get('has_log') else None)
        _o_sys=getattr(mod.sys,'stdout',None); mod.sys.stdout=_fake_stdout
        _o_m=getattr(mod,'_m',None)
        if _o_m is not None: mod._m=lambda: _types.SimpleNamespace(sys=_sys)
        try:
            mod._log_only_write(fx.get('text') or '')
            return str(_cap['written'])
        finally:
            mod.sys.stdout=_o_sys
            if _o_m is not None: mod._m=_o_m

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run

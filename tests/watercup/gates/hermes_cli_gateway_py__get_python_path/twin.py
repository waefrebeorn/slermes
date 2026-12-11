'''twin b442'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/gateway.py'
    PY_FN='get_python_path'
    C_FN='cc442_get_python_path_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import sys as _sys
        _lc=__import__('hermes_cli._launchers',fromlist=['resolve_store_python'])
        _o1=getattr(_lc,'resolve_store_python',None); _lc.resolve_store_python=lambda root: fx.get('resolved')
        _o_exe=_sys.executable; _sys.executable=fx.get('sys_exe') or ''
        try: return mod.get_python_path()
        finally:
            if _o1 is not None: _lc.resolve_store_python=_o1
            _sys.executable=_o_exe

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run

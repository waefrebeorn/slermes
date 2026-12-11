'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/update_cmd.py'
    PY_FN='_detect_venv_python_processes'
    C_FN='cc801_detect_venv_python_processes_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types
        _oldm=mod._m; mod._m=lambda: _types.SimpleNamespace(_is_windows=lambda: False)
        _gmod=mod._detect_venv_python_processes.__globals__
        _oldp=_gmod.get('_psutil'); _gmod['_psutil']=lambda: object()
        try:
            _r=mod._detect_venv_python_processes()
            return str(_r)
        finally:
            mod._m=_oldm; _gmod['_psutil']=_oldp

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run

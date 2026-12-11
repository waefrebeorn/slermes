'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/main.py'
    PY_FN='_try_fast_serve_launch'
    C_FN='cc647_try_fast_serve_launch_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import os as _os
        _saved=_os.environ.get('HERMES_DISABLE_FAST_SERVE_LAUNCH')
        if fx.get('disable'): _os.environ['HERMES_DISABLE_FAST_SERVE_LAUNCH']='1'
        elif 'HERMES_DISABLE_FAST_SERVE_LAUNCH' in _os.environ: del _os.environ['HERMES_DISABLE_FAST_SERVE_LAUNCH']
        try: return str(mod._try_fast_serve_launch())
        finally:
            if _saved is None: _os.environ.pop('HERMES_DISABLE_FAST_SERVE_LAUNCH',None)
            else: _os.environ['HERMES_DISABLE_FAST_SERVE_LAUNCH']=_saved

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run

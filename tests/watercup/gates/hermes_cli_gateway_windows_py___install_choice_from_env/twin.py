'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/gateway_windows.py'
    PY_FN='_install_choice_from_env'
    C_FN='cc475_install_choice_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import os as _os
        _saved=dict(_os.environ)
        if fx.get('raw') is None: _os.environ.pop('HERMES_GW_INSTALL',None)
        else: _os.environ['HERMES_GW_INSTALL']=fx.get('raw')
        try:
            _r=mod._install_choice_from_env('HERMES_GW_INSTALL'); return str(_r)
        finally:
            _os.environ.clear(); _os.environ.update(_saved)

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run

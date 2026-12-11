'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/update_cmd.py'
    PY_FN='_gateway_prompt'
    C_FN='cc795_gateway_prompt_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types
        _g=mod._gateway_prompt.__globals__
        _old=_g.get('_posix_pause')
        _g['_posix_pause']=_types.SimpleNamespace(gateways_paused=lambda: True)
        try:
            _r=mod._gateway_prompt('Proceed?','dflt')
            return str(_r)
        finally: _g['_posix_pause']=_old

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run

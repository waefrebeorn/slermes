'''twin for batch175:_response_model_name.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/relay_llm.py'
    PY_FN = '_response_model_name'
    C_FN = 'cc175_response_model_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types
        if fx.get('kind') == 'dict':
            _resp = {'model': fx.get('model')}
        elif fx.get('kind') == 'obj':
            _resp = _types.SimpleNamespace(model=fx.get('model'))
        else:
            _resp = None
        _r = mod._response_model_name(_resp)
        return str(_r)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

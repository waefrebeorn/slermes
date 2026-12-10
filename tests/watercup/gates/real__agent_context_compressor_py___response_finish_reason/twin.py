'''twin for batch166:_response_finish_reason.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/context_compressor.py'
    PY_FN = '_response_finish_reason'
    C_FN = 'cc166_finish_reason_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types
        import copy as _copy
        if fx.get('choices_empty'):
            _choices = []
        elif fx.get('first_kind') == 'dict':
            _choices = [{'finish_reason': fx.get('reason')}]
        else:
            _choices = [_types.SimpleNamespace(finish_reason=fx.get('reason'))]
        if fx.get('kind') == 'dict':
            _resp = {'choices': _choices}
        elif fx.get('kind') == 'obj':
            _resp = _types.SimpleNamespace(choices=_choices)
        else:
            _resp = None
        return mod._response_finish_reason(_resp)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

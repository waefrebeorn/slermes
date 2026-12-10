'''twin for batch209:_parse_response.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/shell_hooks.py'
    PY_FN = '_parse_response'
    C_FN = 'cc209_parse_response_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy, json as _j
        _o1 = mod._RESPONSE_PARSERS
        _o2 = mod._parse_context
        mod._RESPONSE_PARSERS = {k: (lambda data, _r=_copy.deepcopy(v): _copy.deepcopy(_r))
                                 for k, v in (fx.get('parsers') or {}).items()}
        mod._parse_context = lambda data: _copy.deepcopy(fx.get('context_result'))
        try:
            return _j.dumps(mod._parse_response(fx.get('event') or '', fx.get('stdout') or ''), sort_keys=True)
        finally:
            mod._RESPONSE_PARSERS = _o1
            mod._parse_context = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

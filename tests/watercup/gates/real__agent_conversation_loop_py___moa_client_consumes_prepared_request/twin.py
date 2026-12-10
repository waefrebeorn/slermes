'''twin for batch146:_moa_client_consumes_prepared_request.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/conversation_loop.py'
    PY_FN = '_moa_client_consumes_prepared_request'
    C_FN = 'cc146_moa_consumes_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types
        _kind = fx.get('kind')
        if _kind == 'prepare':
            _client = _types.SimpleNamespace(chat=_types.SimpleNamespace(completions=_types.SimpleNamespace(prepare=lambda req: req)))
        elif _kind == 'noncallable':
            _client = _types.SimpleNamespace(chat=_types.SimpleNamespace(completions=_types.SimpleNamespace(prepare=42)))
        elif _kind == 'nochat':
            _client = _types.SimpleNamespace()
        else:
            _client = _types.SimpleNamespace(chat=_types.SimpleNamespace(completions=_types.SimpleNamespace()))
        return str(mod._moa_client_consumes_prepared_request(_client))

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

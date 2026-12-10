'''twin for batch119:_extract_text.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/moa_loop.py'
    PY_FN = '_extract_text'
    C_FN = 'cc119_extract_text_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types
        _og = mod.get_transport
        def _fake_transport(name):
            def _normalize(response):
                if fx.get('transport_raises'):
                    raise RuntimeError('boom')
                return _types.SimpleNamespace(content=fx.get('transport_content'))
            return _types.SimpleNamespace(normalize_response=_normalize)
        mod.get_transport = _fake_transport
        try:
            if fx.get('has_choices'):
                _resp = _types.SimpleNamespace(choices=[_types.SimpleNamespace(message=_types.SimpleNamespace(content=fx.get('choice_content')))])
            else:
                _resp = _types.SimpleNamespace()
            return mod._extract_text(_resp)
        finally:
            mod.get_transport = _og

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

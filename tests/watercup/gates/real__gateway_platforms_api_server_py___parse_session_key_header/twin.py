'''twin for batch255:_parse_session_key_header.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/platforms/api_server.py'
    PY_FN = '_parse_session_key_header'
    C_FN = 'cc255_parse_key_header_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types, json as _j
        _Sub = type('Sub', (mod.APIServerAdapter,), {})
        _obj = _Sub.__new__(_Sub)
        _obj._api_key = fx.get('api_key')
        _logs = []
        class _L:
            def warning(self, fmt, *a):
                _logs.append([fmt, *[str(x) for x in a]])
            def __getattr__(self, name):
                return lambda *a, **k: None
        _oL = getattr(mod, 'logger', None)
        mod.logger = _L()
        _o1 = getattr(mod, '_error_response', None)
        _o2 = getattr(mod, '_invalid_request', None)
        if _o1 is not None:
            mod._error_response = lambda msg, status=400, **k: f"ERR:{status}:{msg}"
        if _o2 is not None:
            mod._invalid_request = lambda msg, **k: f"INV:{msg}"
        _request = _types.SimpleNamespace(headers={'X-Hermes-Session-Key': fx.get('header') or ''})
        try:
            _key, _resp = _obj._parse_session_key_header(_request)
            return f"{_key if _key is not None else 'None'}|{_resp if _resp is not None else 'None'}|{_j.dumps(_logs, sort_keys=True)}"
        finally:
            if _oL is not None:
                mod.logger = _oL
            if _o1 is not None:
                mod._error_response = _o1
            if _o2 is not None:
                mod._invalid_request = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

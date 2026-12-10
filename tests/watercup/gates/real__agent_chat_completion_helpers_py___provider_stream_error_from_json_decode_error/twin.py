'''twin for batch133:_provider_stream_error_from_json_decode_error.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/chat_completion_helpers.py'
    PY_FN = '_provider_stream_error_from_json_decode_error'
    C_FN = 'cc133_decode_error_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import json as _j
        import agent.redact as _red
        _o1 = mod._sanitize_surrogates
        _o2 = _red.redact_sensitive_text
        mod._sanitize_surrogates = lambda t: fx.get('sanitized') or ''
        _red.redact_sensitive_text = lambda t, force=False, **k: fx.get('redacted') or ''
        try:
            _err = _types_ns = None
            import types as _types
            _err = _types.SimpleNamespace(doc=fx.get('doc'))
            _e = mod._provider_stream_error_from_json_decode_error(_err)
            return f"{_e.status_code}|{_j.dumps(_e.body, sort_keys=True)}|{_e.raw_text}"
        finally:
            mod._sanitize_surrogates = _o1
            _red.redact_sensitive_text = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

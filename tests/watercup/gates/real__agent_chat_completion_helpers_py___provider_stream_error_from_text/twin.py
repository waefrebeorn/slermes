'''twin for batch132:_provider_stream_error_from_text.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/chat_completion_helpers.py'
    PY_FN = '_provider_stream_error_from_text'
    C_FN = 'cc132_stream_error_from_text_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        import json as _j
        _e = self._mod._provider_stream_error_from_text(fx.get('text'), fx.get('finish_reason'))
        if _e is None:
            return 'None'
        return f"{_e.status_code}|{_j.dumps(_e.body, sort_keys=True)}|{_e.raw_text}"

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

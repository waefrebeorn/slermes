'''twin for batch162:replay_compression_warning.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/conversation_compression.py'
    PY_FN = 'replay_compression_warning'
    C_FN = 'cc162_replay_warning_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types
        _cap = []
        def _cb(kind, text):
            _cap.append((kind, str(text)))
            if fx.get('callback_raises'):
                raise RuntimeError('boom')
        _agent = _types.SimpleNamespace(_compression_warning=fx.get('msg'),
                                        status_callback=_cb if fx.get('has_callback') else None)
        mod.replay_compression_warning(_agent)
        if _cap:
            return f"True|{_cap[0][0]}|{_cap[0][1]}"
        return "False|"

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

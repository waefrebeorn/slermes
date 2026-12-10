'''twin for batch133:_estimate_chunk_bytes.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/chat_completion_helpers.py'
    PY_FN = '_estimate_chunk_bytes'
    C_FN = 'cc133_estimate_chunk_bytes_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        import types as _types
        import copy as _copy
        def _ns(v):
            if isinstance(v, dict):
                return _types.SimpleNamespace(**{k: _ns(x) for k, x in v.items()})
            if isinstance(v, list):
                return [_ns(x) for x in v]
            return v
        return str(self._mod._estimate_chunk_bytes(_ns(_copy.deepcopy(fx.get('chunk') or {}))))

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

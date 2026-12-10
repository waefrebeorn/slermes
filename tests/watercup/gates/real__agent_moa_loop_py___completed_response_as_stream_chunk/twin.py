'''twin for batch120:_completed_response_as_stream_chunk.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/moa_loop.py'
    PY_FN = '_completed_response_as_stream_chunk'
    C_FN = 'cc120_stream_chunk_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        import types as _types
        import json as _j
        import copy as _copy
        def _ns(v):
            if isinstance(v, dict):
                return _types.SimpleNamespace(**{k: _ns(x) for k, x in v.items()})
            if isinstance(v, list):
                return [_ns(x) for x in v]
            return v
        _resp = _ns(_copy.deepcopy(fx.get('response') or {}))
        _chunk = self._mod._completed_response_as_stream_chunk(_resp)
        def _plain(v):
            if isinstance(v, _types.SimpleNamespace):
                return {k: _plain(x) for k, x in vars(v).items()}
            if isinstance(v, list):
                return [_plain(x) for x in v]
            return v
        return _j.dumps(_plain(_chunk), sort_keys=True)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

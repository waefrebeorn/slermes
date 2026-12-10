'''twin for batch222:_resolve_review_runtime.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/curator.py'
    PY_FN = '_resolve_review_runtime'
    C_FN = 'cc222_resolve_runtime_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy, json as _j
        _b = mod._resolve_review_runtime(_copy.deepcopy(fx.get('cfg') or {}))
        return f"{_b.provider}|{_b.model}|{_b.explicit_api_key}|{_b.explicit_base_url}|{_j.dumps(_b.request_overrides, sort_keys=True)}"

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

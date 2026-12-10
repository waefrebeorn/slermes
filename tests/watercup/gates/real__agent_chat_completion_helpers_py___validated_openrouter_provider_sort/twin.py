'''twin for batch131:_validated_openrouter_provider_sort.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/chat_completion_helpers.py'
    PY_FN = '_validated_openrouter_provider_sort'
    C_FN = 'cc131_validated_provider_sort_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _o1 = mod._OPENROUTER_PROVIDER_SORT_VALUES
        mod._OPENROUTER_PROVIDER_SORT_VALUES = frozenset(fx.get('allowed') or [])
        try:
            _r = mod._validated_openrouter_provider_sort(fx.get('raw'))
            return _r if isinstance(_r, str) else str(_r)
        finally:
            mod._OPENROUTER_PROVIDER_SORT_VALUES = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

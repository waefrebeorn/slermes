'''twin for batch93:_find_openrouter_slug.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/models.py'
    PY_FN = '_find_openrouter_slug'
    C_FN = 'md93_find_openrouter_slug_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _o = mod.model_ids
        mod.model_ids = lambda: list(fx.get('ids') or [])
        try:
            _r = mod._find_openrouter_slug(fx.get('model_name') or '')
            return _r if isinstance(_r, str) else str(_r)
        finally:
            mod.model_ids = _o

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

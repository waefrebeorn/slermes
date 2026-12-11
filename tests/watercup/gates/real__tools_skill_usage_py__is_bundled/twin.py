'''twin for batch407:is_bundled.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'tools/skill_usage.py'
    PY_FN = 'is_bundled'
    C_FN = 'cc407_is_bundled_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _o1 = getattr(mod, '_read_bundled_names', None)
        if _o1 is not None:
            mod._read_bundled_names = lambda: set(fx.get('names') or [])
        try:
            return str(mod.is_bundled(fx.get('skill_name') or ''))
        finally:
            if _o1 is not None:
                mod._read_bundled_names = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

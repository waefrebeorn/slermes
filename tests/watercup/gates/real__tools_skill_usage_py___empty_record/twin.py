'''twin for batch383:_empty_record.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'tools/skill_usage.py'
    PY_FN = '_empty_record'
    C_FN = 'cc383_empty_record_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import json as _j
        _o1 = getattr(mod, '_now_iso', None)
        _o2 = getattr(mod, 'STATE_ACTIVE', None)
        if _o1 is not None:
            mod._now_iso = lambda: fx.get('now_iso') or ''
        if _o2 is not None:
            mod.STATE_ACTIVE = fx.get('state_active') or ''
        try:
            return _j.dumps(mod._empty_record(), sort_keys=True)
        finally:
            if _o1 is not None:
                mod._now_iso = _o1
            if _o2 is not None:
                mod.STATE_ACTIVE = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

'''twin for batch340:_is_hygiene_preagent_only_cooldown.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/context_compressor.py'
    PY_FN = '_is_hygiene_preagent_only_cooldown'
    C_FN = 'cc340_hygiene_cooldown_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _o1 = getattr(mod, '_HYGIENE_PREAGENT_ONLY_COOLDOWN_MARKERS', None)
        if _o1 is not None:
            mod._HYGIENE_PREAGENT_ONLY_COOLDOWN_MARKERS = list(fx.get('markers') or [])
        try:
            return str(mod._is_hygiene_preagent_only_cooldown(fx.get('error')))
        finally:
            if _o1 is not None:
                mod._HYGIENE_PREAGENT_ONLY_COOLDOWN_MARKERS = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

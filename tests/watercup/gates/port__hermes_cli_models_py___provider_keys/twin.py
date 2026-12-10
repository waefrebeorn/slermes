'''twin for batch320:_provider_keys.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/models.py'
    PY_FN = '_provider_keys'
    C_FN = 'cc320_provider_keys_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import json as _j
        _o1 = getattr(mod, 'normalize_provider', None)
        if _o1 is not None:
            mod.normalize_provider = lambda p: fx.get('normalized') or ''
        try:
            return _j.dumps(sorted(mod._provider_keys(fx.get('provider') or '')), sort_keys=True)
        finally:
            if _o1 is not None:
                mod.normalize_provider = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

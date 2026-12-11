'''twin for batch404:_resolve_provider_prefix.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/models.py'
    PY_FN = '_resolve_provider_prefix'
    C_FN = 'cc404_resolve_prefix_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _o1 = getattr(mod, '_configured_provider_ids', None)
        _o2 = getattr(mod, '_PROVIDER_ALIASES', None)
        if _o1 is not None:
            mod._configured_provider_ids = lambda: list(fx.get('configured') or [])
        if _o2 is not None:
            mod._PROVIDER_ALIASES = dict(fx.get('aliases') or {})
        try:
            _r = mod._resolve_provider_prefix(fx.get('model_name') or '')
            return str(_r) if _r is not None else 'None'
        finally:
            if _o1 is not None:
                mod._configured_provider_ids = _o1
            if _o2 is not None:
                mod._PROVIDER_ALIASES = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

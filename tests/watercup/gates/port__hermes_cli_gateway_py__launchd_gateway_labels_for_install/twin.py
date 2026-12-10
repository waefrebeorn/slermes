'''twin for batch251:launchd_gateway_labels_for_install.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/gateway.py'
    PY_FN = 'launchd_gateway_labels_for_install'
    C_FN = 'cc251_launchd_labels_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types, json as _j
        import hermes_cli.profiles as _prof
        _o1 = getattr(_prof, 'list_profiles', None)
        if _o1 is not None:
            _prof.list_profiles = lambda: [_types.SimpleNamespace(name=p.get('name'), is_default=bool(p.get('is_default'))) for p in (fx.get('profiles') or [])]
        try:
            return _j.dumps(mod.launchd_gateway_labels_for_install(), sort_keys=True)
        finally:
            if _o1 is not None:
                _prof.list_profiles = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

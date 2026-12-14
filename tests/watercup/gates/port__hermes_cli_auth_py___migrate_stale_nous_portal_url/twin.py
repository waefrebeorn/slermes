'''twin for hermes_cli/auth.py:_migrate_stale_nous_portal_url.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/auth_nous.py'
    PY_FN = '_migrate_stale_nous_portal_url'
    C_FN = 'auth53_migrate_stale_nous_portal_url_json'
    NORM_NONE = True

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        import sys as _sys
        import copy as _copy
        _nm = _sys.modules['hermes_cli.auth_nous']
        providers = _copy.deepcopy(fx.get('providers') or {})
        _nm._migrate_stale_nous_portal_url(providers)
        if isinstance(providers, dict):
            return providers.get('nous')
        return providers

    def norm(self, c, result):
        import json as _j
        c.valstr(_j.dumps(result, sort_keys=True))


_t = _Twin()
trace = _t.trace
run = _t.run

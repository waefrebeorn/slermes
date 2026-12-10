'''twin for hermes_cli/nous_account.py:_portal_base_url.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/nous_account.py'
    PY_FN = '_portal_base_url'
    C_FN = 'nf66_portal_base_url_json'
    NORM_NONE = True

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import hermes_cli.auth_nous as _nm
        import copy as _copy
        _o = _nm._nous_portal_env_override
        _nm._nous_portal_env_override = lambda: fx.get('env_override')
        try:
            return mod._portal_base_url(_copy.deepcopy(fx.get('state') or {}))
        finally:
            _nm._nous_portal_env_override = _o

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

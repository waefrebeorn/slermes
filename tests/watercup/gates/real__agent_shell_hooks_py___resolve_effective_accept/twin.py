'''twin for batch211:_resolve_effective_accept.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/shell_hooks.py'
    PY_FN = '_resolve_effective_accept'
    C_FN = 'cc211_resolve_accept_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        import utils as _utils
        _o1 = mod._process_accept
        _o2 = getattr(_utils, 'env_var_enabled', None)
        _o3 = mod._TRUTHY
        mod._process_accept = bool(fx.get('process_accept'))
        mod._TRUTHY = set(fx.get('truthy') or [])
        _utils.env_var_enabled = lambda name: bool(fx.get('env_enabled'))
        try:
            return str(mod._resolve_effective_accept(_copy.deepcopy(fx.get('cfg') or {}), bool(fx.get('arg'))))
        finally:
            mod._process_accept = _o1
            mod._TRUTHY = _o3
            if _o2 is not None:
                _utils.env_var_enabled = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

'''twin for batch307:_resolve_hook_callback_timeout.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/plugins.py'
    PY_FN = '_resolve_hook_callback_timeout'
    C_FN = 'cc307_hook_timeout_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        _o1 = getattr(mod, 'load_config_readonly', None)
        def _load():
            if fx.get('load_raises'):
                raise RuntimeError('boom')
            return _copy.deepcopy(fx.get('cfg'))
        if _o1 is not None:
            mod.load_config_readonly = _load
        try:
            return str(mod._resolve_hook_callback_timeout())
        finally:
            if _o1 is not None:
                mod.load_config_readonly = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

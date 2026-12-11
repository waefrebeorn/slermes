'''twin for batch428:get_task_name.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/gateway_windows.py'
    PY_FN = 'get_task_name'
    C_FN = 'cc428_get_task_name_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _o1 = getattr(mod, '_assert_windows', None)
        if _o1 is not None:
            mod._assert_windows = lambda: None
        _o2 = getattr(mod, '_TASK_NAME_DEFAULT', None)
        mod._TASK_NAME_DEFAULT = fx.get('default') or ''
        _gw = __import__('hermes_cli.gateway', fromlist=['_profile_suffix'])
        _o3 = getattr(_gw, '_profile_suffix', None)
        _gw._profile_suffix = lambda: fx.get('suffix') or ''
        try:
            return mod.get_task_name()
        finally:
            if _o1 is not None:
                mod._assert_windows = _o1
            if _o2 is not None:
                mod._TASK_NAME_DEFAULT = _o2
            if _o3 is not None:
                _gw._profile_suffix = _o3

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

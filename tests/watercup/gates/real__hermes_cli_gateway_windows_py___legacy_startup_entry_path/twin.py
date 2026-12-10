'''twin for batch375:_legacy_startup_entry_path.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/gateway_windows.py'
    PY_FN = '_legacy_startup_entry_path'
    C_FN = 'cc375_legacy_entry_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        from pathlib import Path as _Path
        _o1 = getattr(mod, '_assert_windows', None)
        _o2 = getattr(mod, '_startup_dir', None)
        _o3 = getattr(mod, 'get_task_name', None)
        if _o1 is not None:
            mod._assert_windows = lambda: None
        if _o2 is not None:
            mod._startup_dir = lambda: _Path(fx.get('startup_dir') or '')
        if _o3 is not None:
            mod.get_task_name = lambda: fx.get('task_name') or ''
        try:
            return str(mod._legacy_startup_entry_path())
        finally:
            if _o1 is not None:
                mod._assert_windows = _o1
            if _o2 is not None:
                mod._startup_dir = _o2
            if _o3 is not None:
                mod.get_task_name = _o3

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

'''twin for batch210:allowlist_path.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/shell_hooks.py'
    PY_FN = 'allowlist_path'
    C_FN = 'cc210_allowlist_path_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import pathlib as _pl
        _o1 = getattr(mod, 'get_hermes_home', None)
        _o2 = getattr(mod, 'ALLOWLIST_FILENAME', None)
        mod.get_hermes_home = lambda: _pl.Path(fx.get('home') or '')
        mod.ALLOWLIST_FILENAME = fx.get('filename') or ''
        try:
            return str(mod.allowlist_path())
        finally:
            if _o1 is not None:
                mod.get_hermes_home = _o1
            if _o2 is not None:
                mod.ALLOWLIST_FILENAME = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

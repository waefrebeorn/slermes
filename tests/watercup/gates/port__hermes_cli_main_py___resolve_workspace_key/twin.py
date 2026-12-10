'''twin for batch244:_resolve_workspace_key.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/main.py'
    PY_FN = '_resolve_workspace_key'
    C_FN = 'cc244_workspace_key_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import os as _os
        import hermes_cli._subprocess_compat as _sc
        _o1 = getattr(_sc, 'bounded_git_probe', None)
        if _o1 is not None:
            _sc.bounded_git_probe = lambda *a, **k: fx.get('git_top')
        _o2 = _os.getcwd
        def _getcwd():
            if fx.get('cwd_raises'):
                raise OSError('boom')
            return fx.get('cwd')
        _os.getcwd = _getcwd
        try:
            _r = mod._resolve_workspace_key()
            return str(_r) if _r is not None else 'None'
        finally:
            if _o1 is not None:
                _sc.bounded_git_probe = _o1
            _os.getcwd = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

'''twin for batch392:_resolve_stash_selector.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/update_cmd_stash.py'
    PY_FN = '_resolve_stash_selector'
    C_FN = 'cc392_resolve_stash_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types
        from pathlib import Path as _Path
        import hermes_cli.update_cmd_git as _ug
        _o1 = getattr(_ug, '_git_run', None)
        if _o1 is not None:
            _ug._git_run = lambda cmd, args, cwd, check=False: _types.SimpleNamespace(stdout=fx.get('stdout') or '')
        try:
            _r = mod._resolve_stash_selector(list(fx.get('git_cmd') or []), _Path(fx.get('cwd') or ''), fx.get('stash_ref') or '')
            return _r if _r is not None else 'None'
        finally:
            if _o1 is not None:
                _ug._git_run = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

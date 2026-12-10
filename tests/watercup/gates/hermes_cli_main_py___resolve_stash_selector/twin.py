'''twin for batch77:_resolve_stash_selector.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/update_cmd_stash.py'
    PY_FN = '_resolve_stash_selector'
    C_FN = 'ug77_resolve_stash_json'
    NORM_NONE = True

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import hermes_cli.update_cmd_git as _ug
        import subprocess as _sp
        from types import SimpleNamespace as _NS
        _o = _ug._git_run
        def _fake(*a, **k):
            if fx.get('run_raises'):
                raise _sp.CalledProcessError(1, ['git', 'stash'])
            return _NS(stdout=fx.get('listing') or '')
        _ug._git_run = _fake
        try:
            return mod._resolve_stash_selector(['git'], '/repo', fx.get('stash_ref') or '')
        finally:
            _ug._git_run = _o

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

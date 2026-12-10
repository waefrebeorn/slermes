'''twin for batch77:_has_upstream_remote.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/update_cmd_git.py'
    PY_FN = '_has_upstream_remote'
    C_FN = 'ug77_has_upstream_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        import hermes_cli.update_cmd_git as _ug
        _o = _ug._git_ok
        _ug._git_ok = lambda *a, **k: bool(fx.get('ok'))
        try:
            return _ug._has_upstream_remote(['git'], '/repo')
        finally:
            _ug._git_ok = _o

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

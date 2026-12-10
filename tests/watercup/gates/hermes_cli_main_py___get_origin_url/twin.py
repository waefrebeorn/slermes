'''twin for batch77:_get_origin_url.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/main.py'
    PY_FN = '_get_origin_url'
    C_FN = 'ug77_get_origin_url_json'
    NORM_NONE = True

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        import hermes_cli.update_cmd_git as _ug
        _o = _ug._git_stdout
        def _fake(*a, **k):
            if fx.get('raises'):
                raise RuntimeError('gitfail')
            return fx.get('stdout')
        _ug._git_stdout = _fake
        try:
            return _ug._get_origin_url(['git'], '/repo')
        finally:
            _ug._git_stdout = _o

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

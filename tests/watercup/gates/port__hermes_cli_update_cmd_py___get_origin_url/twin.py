'''twin for batch440:_get_origin_url.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/update_cmd_git.py'
    PY_FN = '_get_origin_url'
    C_FN = 'cc440_get_origin_url_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _ug = __import__('hermes_cli.update_cmd_git', fromlist=['_git_stdout'])
        _o1 = getattr(_ug, '_git_stdout', None)
        if _o1 is not None:
            _ug._git_stdout = lambda git_cmd, args, cwd: fx.get('stdout_url')
        try:
            import pathlib as _pl
            _r = mod._get_origin_url(['git'], _pl.Path('C:/x'))
            return _r if _r is not None else 'None'
        finally:
            if _o1 is not None:
                _ug._git_stdout = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

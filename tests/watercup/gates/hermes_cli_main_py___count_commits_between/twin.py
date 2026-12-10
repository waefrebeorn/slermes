'''twin for batch77:_count_commits_between.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/update_cmd_git.py'
    PY_FN = '_count_commits_between'
    C_FN = 'ug77_count_commits_json'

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
            return _ug._count_commits_between(['git'], '/repo', 'v1', 'HEAD')
        finally:
            _ug._git_stdout = _o

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

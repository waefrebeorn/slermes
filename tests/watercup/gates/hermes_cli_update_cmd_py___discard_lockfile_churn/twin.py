'''twin for batch269:_discard_lockfile_churn.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/update_cmd_git.py'
    PY_FN = '_discard_lockfile_churn'
    C_FN = 'cc269_discard_churn_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types, builtins as _bi, json as _j, contextlib as _ctx
        import hermes_cli.update_cmd_git as _ug
        _calls = []
        def _git_run(git_cmd, args, repo_root, **kw):
            _calls.append(list(args))
            return _types.SimpleNamespace(returncode=int(fx.get('diff_rc') or 0) if list(args) == ['diff', '--name-only'] else 0,
                                          stdout=fx.get('diff_stdout') or '')
        _o1 = getattr(_ug, '_git_run', None)
        if _o1 is not None:
            _ug._git_run = _git_run
        _prints = []
        _op = _bi.print
        _bi.print = lambda *a, **k: _prints.append(' '.join(str(x) for x in a))
        @_ctx.contextmanager
        def _move(paths=None):
            yield paths
        try:
            mod._discard_lockfile_churn(['git'], '/repo', checkout_move=_move)
            _mv = list(fx.get('move_paths') or [])
            return f"{_j.dumps(_calls)}|{_j.dumps(_prints)}|{_j.dumps(_mv) if _prints else _j.dumps([])}"
        finally:
            if _o1 is not None:
                _ug._git_run = _o1
            _bi.print = _op

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

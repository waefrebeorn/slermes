'''twin for batch270:_normalize_managed_eol.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/update_cmd_git.py'
    PY_FN = '_normalize_managed_eol'
    C_FN = 'cc270_normalize_eol_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types, builtins as _bi, json as _j, contextlib as _ctx
        import hermes_cli.update_cmd_git as _ug
        import hermes_cli.update_custody as _uc
        _calls = []
        _state = {'probe': 0}
        def _result(rc, out):
            return _types.SimpleNamespace(returncode=rc, stdout=out)
        def _git_run(git_cmd, args, repo_root, **kw):
            _calls.append(['__gitrun__'] + list(args))
            return _result(0, fx.get('autocrlf') or '')
        def _run_git(probe, args, cwd=None, **kw):
            _calls.append(list(probe) + list(args))
            _args = list(args)
            if _args[:1] == ['diff']:
                _state['probe'] += 1
                if _state['probe'] == 1:
                    return _result(int(fx.get('p1_rc') or 0), fx.get('p1_out') or '')
                return _result(int(fx.get('p1_rc') or 0), fx.get('p1b_out') or '')
            if '--numstat' in _args:
                _n = _state['probe']
                return _result(int(fx.get('p2_rc') or 0), (fx.get('p2_out') if _n <= 1 else fx.get('p2b_out')) or '')
            return _result(0, '')
        _moves = []
        @_ctx.contextmanager
        def _move(paths=None):
            _moves.extend(paths or [])
            yield paths
        _o1 = getattr(_ug, '_git_run', None)
        _o2 = getattr(_uc, 'run_git', None)
        _o3 = getattr(_ug, 'run_git', None)
        if _o1 is not None:
            _ug._git_run = _git_run
        if _o2 is not None:
            _uc.run_git = _run_git
        _prints = []
        _op = _bi.print
        _bi.print = lambda *a, **k: _prints.append(' '.join(str(x) for x in a))
        try:
            mod._normalize_managed_eol(list(fx.get('git_cmd') or ['git']), '/repo', checkout_move=_move)
            _render_calls = [c for c in _calls if c[:1] != ['__gitrun__']]
            return f"{_j.dumps(_render_calls)}|{_j.dumps(_prints)}|{_j.dumps(_moves) if _prints else _j.dumps([])}"
        finally:
            if _o1 is not None:
                _ug._git_run = _o1
            if _o2 is not None:
                _uc.run_git = _o2
            _bi.print = _op

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

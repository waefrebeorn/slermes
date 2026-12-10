'''twin for batch74:_branch_head_label.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/update_cmd_git.py'
    PY_FN = '_branch_head_label'
    C_FN = 'uc74_branch_head_label_json'
    NORM_NONE = True

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import hermes_cli.update_cmd as _uc
        import hermes_cli.update_custody as _cust
        from types import SimpleNamespace as _NS
        def _run_git(cmd, args, cwd=None, **k):
            if fx.get('run_raises'):
                raise RuntimeError('gitfail')
            if '--abbrev-ref' in args:
                return _NS(stdout=fx.get('branch') or '', returncode=fx.get('branch_rc') or 0)
            return _NS(stdout=fx.get('sha') or '', returncode=fx.get('sha_rc') or 0)
        _org, _om = _cust.run_git, _uc._m
        _cust.run_git = _run_git
        _uc._m = lambda: _NS(PROJECT_ROOT='/repo')
        try:
            return mod._branch_head_label()
        finally:
            _cust.run_git = _org
            _uc._m = _om

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

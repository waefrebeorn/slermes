'''twin for batch77:_get_origin_url.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/update_cmd_git.py'
    PY_FN = '_get_origin_url'
    C_FN = 'ug77_get_origin_url_json'
    NORM_NONE = True

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        import hermes_cli.update_cmd_git as _ug
        import hermes_cli.update_cmd as _uc
        import subprocess as _sp
        # Patch the INNER runner, not _git_stdout: the real wrapper is
        # `with suppress(Exception): ... return None`, so a failure must surface as a
        # failed git run (CalledProcessError) that the wrapper swallows. Patching the
        # wrapper and raising bypassed the suppression and the (correct) NULL looked wrong.
        _o = _uc._git_run
        class _R:
            def __init__(self, rc, out):
                self.returncode = rc
                self.stdout = out
        def _fake(*a, **k):
            if fx.get('raises'):
                raise _sp.CalledProcessError(1, ['git', 'remote'])
            # keep None as None: .strip() on it raises INSIDE `with suppress(Exception)`,
            # which is the reference's own 'no output' path (a real subprocess never returns None)
            return _R(0, fx.get('stdout'))
        _uc._git_run = _fake
        try:
            return _ug._get_origin_url(['git'], '/repo')
        finally:
            _uc._git_run = _o

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

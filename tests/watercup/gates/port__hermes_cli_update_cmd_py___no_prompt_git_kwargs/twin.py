'''twin for batch372:no_prompt_git_kwargs.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/update_cmd.py'
    PY_FN = 'no_prompt_git_kwargs'
    C_FN = 'cc372_no_prompt_kwargs_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import hermes_cli._subprocess_compat as _compat
        import os as _os, subprocess as _sp, json as _j
        _saved_env = dict(_os.environ)
        _os.environ.clear()
        _os.environ.update(fx.get('env') or {})
        _o1 = getattr(_compat, 'windows_hide_flags', None)
        if _o1 is not None:
            _compat.windows_hide_flags = lambda: int(fx.get('hide_flags') or 0)
        try:
            _r = _compat.no_prompt_git_kwargs()
            return _j.dumps({'stdin': _r.get('stdin'), 'env': _r.get('env'), 'creationflags': _r.get('creationflags')}, sort_keys=True)
        finally:
            _os.environ.clear()
            _os.environ.update(_saved_env)
            if _o1 is not None:
                _compat.windows_hide_flags = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

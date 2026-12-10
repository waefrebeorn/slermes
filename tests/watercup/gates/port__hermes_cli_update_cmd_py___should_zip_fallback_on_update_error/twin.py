'''twin for batch372:_should_zip_fallback_on_update_error.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/update_cmd.py'
    PY_FN = '_should_zip_fallback_on_update_error'
    C_FN = 'cc372_should_zip_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import subprocess as _sp, types as _types
        _exc = _sp.CalledProcessError(1, 'git') if fx.get('is_cpe') else ValueError('x')
        _o1 = getattr(mod, '_called_process_error_is_git', None)
        if _o1 is not None:
            mod._called_process_error_is_git = lambda exc: bool(fx.get('is_git'))
        _fake_m = _types.SimpleNamespace(_is_windows=lambda: bool(fx.get('is_windows')), PROJECT_ROOT='root')
        _o2 = getattr(mod, '_m', None)
        if _o2 is not None:
            mod._m = lambda: _fake_m
        _commit = getattr(mod, '_commit', None)
        _o3 = getattr(_commit, 'run_checkout_untouched', None) if _commit is not None else None
        if _commit is not None and _o3 is not None:
            _commit.run_checkout_untouched = lambda root: bool(fx.get('untouched'))
        try:
            return str(mod._should_zip_fallback_on_update_error(_exc))
        finally:
            if _o1 is not None:
                mod._called_process_error_is_git = _o1
            if _o2 is not None:
                mod._m = _o2
            if _commit is not None and _o3 is not None:
                _commit.run_checkout_untouched = _o3

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

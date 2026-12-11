'''twin for batch420:_termux_bundled_skills_sync_needed.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/main.py'
    PY_FN = '_termux_bundled_skills_sync_needed'
    C_FN = 'cc420_skills_sync_needed_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import os as _os, types as _types
        _o_environ = dict(_os.environ)
        if fx.get('force_env') is not None:
            _os.environ['HERMES_TERMUX_FORCE_SKILLS_SYNC'] = fx.get('force_env')
        else:
            _os.environ.pop('HERMES_TERMUX_FORCE_SKILLS_SYNC', None)
        _o1 = getattr(mod, '_is_termux_startup_environment', None)
        _o2 = getattr(mod, '_termux_bundled_skills_stamp_path', None)
        _o3 = getattr(mod, '_termux_bundled_skills_fingerprint', None)
        if _o1 is not None:
            mod._is_termux_startup_environment = lambda *a, **kw: bool(fx.get('is_termux'))
        if _o2 is not None:
            def _stamp():
                if fx.get('raises'):
                    raise OSError('x')
                return _types.SimpleNamespace(read_text=lambda encoding=None: fx.get('stamp_text') or '')
            mod._termux_bundled_skills_stamp_path = _stamp
        if _o3 is not None:
            mod._termux_bundled_skills_fingerprint = lambda: fx.get('fingerprint') or ''
        try:
            return str(mod._termux_bundled_skills_sync_needed())
        finally:
            _os.environ.clear(); _os.environ.update(_o_environ)
            if _o1 is not None:
                mod._is_termux_startup_environment = _o1
            if _o2 is not None:
                mod._termux_bundled_skills_stamp_path = _o2
            if _o3 is not None:
                mod._termux_bundled_skills_fingerprint = _o3

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

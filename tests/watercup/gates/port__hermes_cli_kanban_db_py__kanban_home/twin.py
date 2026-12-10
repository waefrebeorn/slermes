'''twin for batch258:kanban_home.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/kanban_db.py'
    PY_FN = 'kanban_home'
    C_FN = 'cc258_kanban_home_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import os as _os, pathlib as _pl
        import hermes_constants as _hc
        _had = 'HERMES_KANBAN_HOME' in _os.environ
        _old = _os.environ.get('HERMES_KANBAN_HOME')
        if fx.get('env_override') is None:
            _os.environ.pop('HERMES_KANBAN_HOME', None)
        else:
            _os.environ['HERMES_KANBAN_HOME'] = fx.get('env_override')
        _o1 = getattr(_hc, 'get_default_hermes_root', None)
        if _o1 is not None:
            _hc.get_default_hermes_root = lambda: _pl.Path(fx.get('default_root') or '')
        try:
            return str(mod.kanban_home())
        finally:
            if _had:
                _os.environ['HERMES_KANBAN_HOME'] = _old
            else:
                _os.environ.pop('HERMES_KANBAN_HOME', None)
            if _o1 is not None:
                _hc.get_default_hermes_root = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

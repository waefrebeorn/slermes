'''twin for batch83:_path_search_names.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/kanban_db_dispatch.py'
    PY_FN = '_path_search_names'
    C_FN = 'kd83_path_search_names_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import os as _os
        import hermes_cli.kanban_db as _kb
        import json as _j2
        _ow = _kb._IS_WINDOWS
        _k = 'PATHEXT'
        _had = _k in _os.environ
        _old = _os.environ.get(_k)
        _kb._IS_WINDOWS = bool(fx.get('is_windows'))
        try:
            if fx.get('pathext') is None:
                _os.environ.pop(_k, None)
            else:
                _os.environ[_k] = fx.get('pathext')
            return _j2.dumps(mod._path_search_names(fx.get('command') or ''))
        finally:
            _kb._IS_WINDOWS = _ow
            if _had:
                _os.environ[_k] = _old
            else:
                _os.environ.pop(_k, None)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

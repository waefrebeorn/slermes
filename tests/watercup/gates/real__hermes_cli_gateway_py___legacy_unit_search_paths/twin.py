'''twin for batch363:_legacy_unit_search_paths.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/gateway.py'
    PY_FN = '_legacy_unit_search_paths'
    C_FN = 'cc363_legacy_paths_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        from pathlib import Path as _Path
        import json as _j
        _o1 = getattr(mod, 'user_systemd_unit_dir', None)
        _o2 = getattr(mod, '_SYSTEM_UNIT_DIR', None)
        if _o1 is not None:
            mod.user_systemd_unit_dir = lambda: _Path(fx.get('user_dir') or '')
        if _o2 is not None:
            mod._SYSTEM_UNIT_DIR = _Path(fx.get('system_dir') or '')
        try:
            _r = mod._legacy_unit_search_paths()
            return _j.dumps([[bool(a), str(b)] for a, b in _r], sort_keys=True)
        finally:
            if _o1 is not None:
                mod.user_systemd_unit_dir = _o1
            if _o2 is not None:
                mod._SYSTEM_UNIT_DIR = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

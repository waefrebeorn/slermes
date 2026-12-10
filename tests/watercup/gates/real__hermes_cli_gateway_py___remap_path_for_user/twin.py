'''twin for batch365:_remap_path_for_user.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/gateway.py'
    PY_FN = '_remap_path_for_user'
    C_FN = 'cc365_remap_path_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        from pathlib import Path as _Path
        _orig_home = _Path.home
        _Path.home = classmethod(lambda cls: _Path(fx.get('current_home') or ''))
        try:
            return str(mod._remap_path_for_user(fx.get('path') or '', fx.get('target_home') or '')).replace('/', chr(92))
        finally:
            _Path.home = _orig_home

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

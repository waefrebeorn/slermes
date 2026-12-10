'''twin for batch310:_get_scope_lock_path.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/status.py'
    PY_FN = '_get_scope_lock_path'
    C_FN = 'cc310_scope_lock_path_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import pathlib as _pl
        _o1 = getattr(mod, '_get_lock_dir', None)
        _o2 = getattr(mod, '_scope_hash', None)
        if _o1 is not None:
            mod._get_lock_dir = lambda: _pl.Path(fx.get('lock_dir') or '')
        if _o2 is not None:
            mod._scope_hash = lambda identity: fx.get('hash16') or ''
        try:
            return str(mod._get_scope_lock_path(fx.get('scope') or '', 'identity'))
        finally:
            if _o1 is not None:
                mod._get_lock_dir = _o1
            if _o2 is not None:
                mod._scope_hash = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

'''twin for batch315:_toolset_has_exposable_tools.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'tools/registry.py'
    PY_FN = '_toolset_has_exposable_tools'
    C_FN = 'cc315_exposable_tools_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types, copy as _copy
        _entries = []
        for _e in _copy.deepcopy(fx.get('entries') or []):
            _chk = _e.get('check')
            _entries.append(_types.SimpleNamespace(toolset=_e.get('toolset') or '', check_fn=(lambda v=_chk: bool(v)) if _chk is not None else None))
        class _Self(mod.ToolRegistry):
            pass
        _fn = getattr(_Self, '_toolset_has_exposable_tools')
        _self = _Self.__new__(_Self)
        return str(_fn(_self, fx.get('toolset') or '', _entries))

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

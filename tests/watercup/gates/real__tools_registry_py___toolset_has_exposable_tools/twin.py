'''twin for batch390:_toolset_has_exposable_tools.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'tools/registry.py'
    PY_FN = '_toolset_has_exposable_tools'
    C_FN = 'cc390_toolset_exposable_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types
        _self = mod.ToolRegistry.__new__(mod.ToolRegistry)
        _entries = []
        for _e in (fx.get('entries') or []):
            _fn = (lambda: True) if _e.get('has_check') else None
            _entries.append(_types.SimpleNamespace(toolset=_e.get('toolset'), check_fn=_fn))
        _results = {}
        _vals = [e.get('check_result') for e in (fx.get('entries') or [])]
        _orig = getattr(mod, '_memo_check', None)
        _order = [_e.check_fn for _e in _entries]
        def _fake(fn, memo):
            _idx = _order.index(fn) if fn in _order else -1
            return bool(_vals[_idx]) if _idx >= 0 else False
        _g = mod.ToolRegistry._toolset_has_exposable_tools.__globals__
        _o2 = _g.get('_memo_check')
        if _o2 is not None:
            _g['_memo_check'] = _fake
        try:
            return str(_self._toolset_has_exposable_tools(fx.get('toolset') or '', _entries))
        finally:
            if _o2 is not None:
                _g['_memo_check'] = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

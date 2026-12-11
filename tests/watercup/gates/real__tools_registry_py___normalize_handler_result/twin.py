'''twin for batch390:_normalize_handler_result.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'tools/registry.py'
    PY_FN = '_normalize_handler_result'
    C_FN = 'cc390_normalize_result_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy, json as _j
        _o1 = getattr(mod, '_bound_json_error_result', None) or getattr(getattr(mod.ToolRegistry, '_normalize_handler_result', None), '__globals__', {}).get('_bound_json_error_result')
        _o2 = getattr(mod, 'tool_error', None) or getattr(getattr(mod.ToolRegistry, '_normalize_handler_result', None), '__globals__', {}).get('tool_error')
        _g = mod.ToolRegistry._normalize_handler_result.__func__.__globals__ if hasattr(mod.ToolRegistry._normalize_handler_result, '__func__') else mod.ToolRegistry._normalize_handler_result.__globals__
        if _o1 is not None:
            _g['_bound_json_error_result'] = lambda s: fx.get('bound')
        if _o2 is not None:
            _g['tool_error'] = lambda *a, **kw: _copy.deepcopy(fx.get('error_result'))
        try:
            _r = mod.ToolRegistry._normalize_handler_result(fx.get('name') or '', _copy.deepcopy(fx.get('result')))
            return _j.dumps(_r, sort_keys=True) if isinstance(_r, (dict, list)) else str(_r)
        finally:
            if _o1 is not None:
                _g['_bound_json_error_result'] = _o1
            if _o2 is not None:
                _g['tool_error'] = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

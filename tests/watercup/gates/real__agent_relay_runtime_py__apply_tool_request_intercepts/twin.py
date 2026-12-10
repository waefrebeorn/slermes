'''twin for batch180:apply_tool_request_intercepts.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/relay_runtime.py'
    PY_FN = 'apply_tool_request_intercepts'
    C_FN = 'cc180_apply_intercepts_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types
        import copy as _copy
        import json as _j
        _o1 = mod.get_runtime
        _runtime = None
        if fx.get('runtime_kind') == 'ok':
            _runtime = _types.SimpleNamespace(
                apply_tool_request_intercepts=lambda session_id=None, tool_name=None, args=None: _copy.deepcopy(fx.get('method_result')))
        mod.get_runtime = lambda create=True: _runtime
        try:
            _r = mod.apply_tool_request_intercepts(session_id=fx.get('session_id') or '', tool_name='bash',
                                                   args=_copy.deepcopy(fx.get('args') or {}))
            return _j.dumps(_r, sort_keys=True)
        finally:
            mod.get_runtime = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

'''twin for batch216:run_once.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/shell_hooks.py'
    PY_FN = 'run_once'
    C_FN = 'cc216_run_once_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types, copy as _copy, json as _j
        _o1 = mod._spawn
        _o2 = mod._serialize_payload
        _o3 = mod._evaluate_result
        mod._spawn = lambda spec, payload: _copy.deepcopy(fx.get('spawn_result'))
        mod._serialize_payload = lambda event, kwargs: fx.get('payload_str') or ''
        mod._evaluate_result = lambda spec, r: _copy.deepcopy(fx.get('eval_result'))
        _spec = _types.SimpleNamespace(event='pre_tool_call')
        try:
            return _j.dumps(mod.run_once(_spec, {}), sort_keys=True)
        finally:
            mod._spawn = _o1
            mod._serialize_payload = _o2
            mod._evaluate_result = _o3

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

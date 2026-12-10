'''twin for batch187:get_sanitizer_heal_stats.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/agent_runtime_helpers.py'
    PY_FN = 'get_sanitizer_heal_stats'
    C_FN = 'cc187_heal_stats_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy, json as _j
        _o1 = mod._empty_heal_log_state
        _o2 = mod._empty_heal_user_notified
        mod._empty_heal_log_state = _copy.deepcopy(fx.get('state') or {})
        mod._empty_heal_user_notified = set(fx.get('notified') or [])
        try:
            return _j.dumps(mod.get_sanitizer_heal_stats(), sort_keys=True)
        finally:
            mod._empty_heal_log_state = _o1
            mod._empty_heal_user_notified = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

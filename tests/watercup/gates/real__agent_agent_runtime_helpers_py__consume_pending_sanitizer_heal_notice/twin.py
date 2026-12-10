'''twin for batch187:consume_pending_sanitizer_heal_notice.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/agent_runtime_helpers.py'
    PY_FN = 'consume_pending_sanitizer_heal_notice'
    C_FN = 'cc187_consume_heal_notice_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        _o1 = mod._session_id_for_heal_log
        _o2 = mod._empty_heal_pending_notice
        mod._session_id_for_heal_log = lambda: _copy.deepcopy(fx.get('session'))
        mod._empty_heal_pending_notice = _copy.deepcopy(fx.get('notices') or {})
        try:
            _r = mod.consume_pending_sanitizer_heal_notice()
            return 'None' if _r is None else str(_r)
        finally:
            mod._session_id_for_heal_log = _o1
            mod._empty_heal_pending_notice = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

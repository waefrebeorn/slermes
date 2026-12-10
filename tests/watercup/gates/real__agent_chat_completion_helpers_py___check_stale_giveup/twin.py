'''twin for batch136:_check_stale_giveup.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/chat_completion_helpers.py'
    PY_FN = '_check_stale_giveup'
    C_FN = 'cc136_check_stale_giveup_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types
        _o1 = mod.stale_giveup
        mod.stale_giveup = lambda: fx.get('giveup') or 0
        try:
            _agent = _types.SimpleNamespace(_consecutive_stale_streams=fx.get('agent_streak'))
            mod._check_stale_giveup(_agent)
            return 'None'
        finally:
            mod.stale_giveup = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

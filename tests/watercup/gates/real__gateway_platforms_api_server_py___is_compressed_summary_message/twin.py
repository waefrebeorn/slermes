'''twin for batch367:_is_compressed_summary_message.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/platforms/api_server.py'
    PY_FN = '_is_compressed_summary_message'
    C_FN = 'cc367_is_summary_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        import session_rules.turns as _turns
        _o1 = getattr(_turns, 'is_compaction_summary_message', None)
        if _o1 is not None:
            _turns.is_compaction_summary_message = lambda message: bool(fx.get('is_summary'))
        try:
            return str(mod._is_compressed_summary_message(_copy.deepcopy(fx.get('message'))))
        finally:
            if _o1 is not None:
                _turns.is_compaction_summary_message = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

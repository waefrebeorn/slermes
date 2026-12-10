'''twin for batch160:conversation_history_after_compression.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/conversation_compression.py'
    PY_FN = 'conversation_history_after_compression'
    C_FN = 'cc160_history_after_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types
        import copy as _copy
        import json as _j
        _agent = _types.SimpleNamespace(_last_compression_attempt_recorded=fx.get('recorded'),
                                        _last_compression_attempt_in_place=fx.get('in_place_attempt'),
                                        _last_compaction_in_place=fx.get('in_place_legacy'))
        _r = mod.conversation_history_after_compression(
            _agent, _copy.deepcopy(fx.get('messages')), _copy.deepcopy(fx.get('previous')))
        return _j.dumps(_r, sort_keys=True)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

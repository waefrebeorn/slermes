'''twin for batch331:_find_inflight_user_task.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/context_compressor.py'
    PY_FN = '_find_inflight_user_task'
    C_FN = 'cc331_find_inflight_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy, json as _j
        import agent.conversation_compression as _cc
        _msgs = _copy.deepcopy(fx.get('messages') or [])
        _idx_by_id = {id(m): i for i, m in enumerate(_msgs)}
        def _pick(key):
            def _f(msg):
                _src = fx.get(key) or []
                _i = _idx_by_id.get(id(msg), -1)
                return bool(_src[_i]) if 0 <= _i < len(_src) else False
            return _f
        class _Sub(mod.ContextCompressor):
            @classmethod
            def _is_actionable_user_turn(cls, msg):
                return _pick('actionable')(msg)
            @classmethod
            def _has_merged_inflight_replay(cls, msg):
                return _pick('merged')(msg)
        _o1 = getattr(_cc, '_is_real_user_message', None)
        if _o1 is not None:
            _cc._is_real_user_message = _pick('real')
        try:
            _r = _Sub._find_inflight_user_task(_msgs)
            return _j.dumps(_r, sort_keys=True) if _r is not None else 'None'
        finally:
            if _o1 is not None:
                _cc._is_real_user_message = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

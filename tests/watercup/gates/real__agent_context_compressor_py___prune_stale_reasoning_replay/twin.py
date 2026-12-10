'''twin for batch337:_prune_stale_reasoning_replay.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/context_compressor.py'
    PY_FN = '_prune_stale_reasoning_replay'
    C_FN = 'cc337_prune_replay_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        _o1 = getattr(mod, '_last_index_with_role', None)
        _o2 = getattr(mod, 'drop_shadowed_checkpoints', None)
        _o3 = getattr(mod, '_STALE_REPLAY_PRUNE_KEYS', None)
        if _o1 is not None:
            mod._last_index_with_role = lambda messages, role: int(fx.get('last_user_idx') if fx.get('last_user_idx') is not None else -1)
        if _o2 is not None:
            _state = {'i': 0}
            def _drop(messages, key, before=0):
                _drops = fx.get('drops') or []
                _i = _state['i']
                _state['i'] += 1
                return set(_drops[_i]) if _i < len(_drops) else set()
            mod.drop_shadowed_checkpoints = _drop
        if _o3 is not None:
            mod._STALE_REPLAY_PRUNE_KEYS = list(fx.get('keys') or [])
        try:
            return str(mod._prune_stale_reasoning_replay(_copy.deepcopy(fx.get('messages') or [])))
        finally:
            if _o1 is not None:
                mod._last_index_with_role = _o1
            if _o2 is not None:
                mod.drop_shadowed_checkpoints = _o2
            if _o3 is not None:
                mod._STALE_REPLAY_PRUNE_KEYS = _o3

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

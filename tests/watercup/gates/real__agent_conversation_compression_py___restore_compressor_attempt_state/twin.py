'''twin for batch155:_restore_compressor_attempt_state.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/conversation_compression.py'
    PY_FN = '_restore_compressor_attempt_state'
    C_FN = 'cc155_restore_attempt_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types
        import copy as _copy
        import json as _j
        _o1 = mod._compressor_attempt_is_current
        _o2 = mod._rollback_durable_cooldown
        mod._compressor_attempt_is_current = lambda comp, gen: bool(fx.get('is_current'))
        _rb = []
        mod._rollback_durable_cooldown = lambda *a: _rb.append(a)
        _comp = _types.SimpleNamespace(**_copy.deepcopy(fx.get('initial') or {}))
        try:
            mod._restore_compressor_attempt_state(
                _comp, _copy.deepcopy(fx.get('snapshot') or {}),
                durable_cooldown_authoritative=fx.get('authoritative'),
                attempt_generation=fx.get('generation'))
            _outcome = 'stale1' if (fx.get('generation') is not None and not fx.get('is_current')) else ('rollback' if _rb else 'norollback')
            return f"{_outcome}|{_j.dumps({k: v for k, v in vars(_comp).items() if type(v).__name__ != 'lock'}, sort_keys=True)}"
        finally:
            mod._compressor_attempt_is_current = _o1
            mod._rollback_durable_cooldown = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

'''twin for batch97:apply_reasoning_content_policy.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/message_sanitization.py'
    PY_FN = 'apply_reasoning_content_policy'
    C_FN = 'ms97_apply_policy_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        import json as _j
        _api = _copy.deepcopy(fx.get('api') or {})
        _carriers = None if fx.get('carriers') is None else frozenset(fx.get('carriers'))
        mod.apply_reasoning_content_policy(_copy.deepcopy(fx.get('source') or {}), _api,
                                           bool(fx.get('pad')), _carriers)
        return _j.dumps(_api, sort_keys=True)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

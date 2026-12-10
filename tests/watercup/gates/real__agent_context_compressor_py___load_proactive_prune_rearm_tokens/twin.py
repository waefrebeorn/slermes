'''twin for batch350:_load_proactive_prune_rearm_tokens.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/context_compressor.py'
    PY_FN = '_load_proactive_prune_rearm_tokens'
    C_FN = 'cc350_load_rearm_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        class _Self(mod.ContextCompressor):
            def _load_durable(self, attr, op, label, conv, default, *a, **kw):
                _stored = fx.get('stored_map') or {}
                setattr(self, attr, conv(_stored[attr]) if attr in _stored else default)
        _self = _Self.__new__(_Self)
        _self._load_proactive_prune_rearm_tokens()
        return '|'.join(f"{k}={getattr(_self, k, 0)}" for k in (fx.get('keys') or []))

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

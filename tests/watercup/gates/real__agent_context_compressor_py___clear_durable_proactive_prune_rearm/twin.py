'''twin for batch351:_clear_durable_proactive_prune_rearm.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/context_compressor.py'
    PY_FN = '_clear_durable_proactive_prune_rearm'
    C_FN = 'cc351_clear_rearm_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import json as _j
        _captured = {}
        class _Self(mod.ContextCompressor):
            def _durable_write(self, op, label, value):
                _captured['value'] = value
        _o1 = getattr(mod, 'PROACTIVE_PRUNE_MODEL_CONFIG_CLEAR', None)
        if _o1 is not None:
            mod.PROACTIVE_PRUNE_MODEL_CONFIG_CLEAR = dict(fx.get('clear_map') or {})
        _self = _Self.__new__(_Self)
        try:
            _self._clear_durable_proactive_prune_rearm()
            return _j.dumps(_captured.get('value'), sort_keys=True)
        finally:
            if _o1 is not None:
                mod.PROACTIVE_PRUNE_MODEL_CONFIG_CLEAR = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

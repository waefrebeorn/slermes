'''twin for batch353:_refresh_durable_guards.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/context_compressor.py'
    PY_FN = '_refresh_durable_guards'
    C_FN = 'cc353_refresh_guards_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import json as _j
        _calls = []
        class _Self(mod.ContextCompressor):
            def get_active_compression_failure_cooldown(self, refresh=False):
                _calls.append(['cooldown'])
                if fx.get('cooldown_raises'):
                    raise RuntimeError('x')
            def _load_ineffective_compression_count(self):
                _calls.append(['ineffective-count'])
                if fx.get('load_raises'):
                    raise RuntimeError('y')
        _self = _Self.__new__(_Self)
        _self._refresh_durable_guards()
        return _j.dumps(_calls)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

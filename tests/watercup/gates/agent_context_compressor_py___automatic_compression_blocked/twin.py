'''twin for batch335:_automatic_compression_blocked.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/context_compressor.py'
    PY_FN = '_automatic_compression_blocked'
    C_FN = 'cc335_blocked_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import json as _j
        _calls = []
        _seq = list(fx.get('local_seq') or [])
        class _Self(mod.ContextCompressor):
            def _automatic_compression_blocked_locally(self, *, ignore_cooldown=False):
                _calls.append(['locally', str(ignore_cooldown)])
                return bool(_seq.pop(0)) if _seq else False
            def _refresh_durable_guards(self):
                _calls.append(['refresh_durable_guards'])
        _self = _Self.__new__(_Self)
        _r = _self._automatic_compression_blocked(ignore_cooldown=bool(fx.get('ignore_cooldown')))
        return f"{_r}|{_j.dumps(_calls)}"

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

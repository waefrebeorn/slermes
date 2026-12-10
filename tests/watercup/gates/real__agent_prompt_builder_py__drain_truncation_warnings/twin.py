'''twin for batch184:drain_truncation_warnings.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/prompt_builder.py'
    PY_FN = 'drain_truncation_warnings'
    C_FN = 'cc184_drain_warnings_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        import json as _j
        _tok = mod._truncation_warnings.set(_copy.deepcopy(fx.get('warnings')))
        try:
            _d = mod.drain_truncation_warnings()
            _rem = mod._truncation_warnings.get()
            return f"{_j.dumps(_d, sort_keys=True)}|{_j.dumps(_rem, sort_keys=True)}"
        finally:
            mod._truncation_warnings.reset(_tok)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

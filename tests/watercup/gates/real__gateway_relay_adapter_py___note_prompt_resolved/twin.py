'''twin for batch264:RelayAdapter._note_prompt_resolved.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/relay/adapter.py'
    PY_FN = 'RelayAdapter._note_prompt_resolved'
    C_FN = 'cc264_note_resolved_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types, copy as _copy
        _Sub = type('Sub', (mod.RelayAdapter,), {})
        _obj = _Sub.__new__(_Sub)
        import time as _time, json as _j
        _obj._resolved_prompts = {k: 0.0 for k in (fx.get('seed_keys') or [])}
        _o1 = _time.time
        _time.time = lambda: float(fx.get('now') or 0)
        try:
            _obj._note_prompt_resolved(fx.get('prompt_id'))
            return _j.dumps(list(_obj._resolved_prompts.keys()), sort_keys=True)
        finally:
            _time.time = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

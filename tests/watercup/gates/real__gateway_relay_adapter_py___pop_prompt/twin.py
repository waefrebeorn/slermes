'''twin for batch263:RelayAdapter._pop_prompt.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/relay/adapter.py'
    PY_FN = 'RelayAdapter._pop_prompt'
    C_FN = 'cc263_pop_prompt_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types, copy as _copy
        _Sub = type('Sub', (mod.RelayAdapter,), {})
        _obj = _Sub.__new__(_Sub)
        import time as _time, json as _j
        _obj._pending_prompts = {}
        if fx.get('exists'):
            _obj._pending_prompts[fx.get('prompt_id') or ''] = _copy.deepcopy(fx.get('state'))
        _o1 = _time.time
        _time.time = lambda: float(fx.get('now') or 0)
        try:
            _r = _obj._pop_prompt(fx.get('prompt_id'))
            _rem = list(_obj._pending_prompts.keys())
            if not fx.get('exists'):
                _rem = [fx.get('prompt_id') or '']
            return f"{_j.dumps(_r, sort_keys=True) if _r is not None else 'None'}|{_j.dumps(_rem, sort_keys=True)}"
        finally:
            _time.time = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

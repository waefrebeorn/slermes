'''twin for batch264:RelayAdapter._mint_prompt.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/relay/adapter.py'
    PY_FN = 'RelayAdapter._mint_prompt'
    C_FN = 'cc264_mint_prompt_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types, copy as _copy
        _Sub = type('Sub', (mod.RelayAdapter,), {})
        _obj = _Sub.__new__(_Sub)
        import secrets as _secrets, time as _time, json as _j
        _obj._prompt_owner_nonce = fx.get('nonce') or ''
        _obj._pending_prompts = _copy.deepcopy(fx.get('seed_pending') or {})
        _o1 = _secrets.token_hex
        _secrets.token_hex = lambda n=4: fx.get('hex') or ''
        _o2 = _time.time
        _time.time = lambda: float(fx.get('now') or 0)
        try:
            _pid = _obj._mint_prompt(fx.get('kind') or '', _copy.deepcopy(fx.get('state') or {}), float(fx.get('timeout_s') or 3600.0))
            return f"{_pid}|{_j.dumps(_obj._pending_prompts, sort_keys=True)}"
        finally:
            _secrets.token_hex = _o1
            _time.time = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

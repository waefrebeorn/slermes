'''twin for batch130:openai_codex_stale_timeout_floor.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/chat_completion_helpers.py'
    PY_FN = 'openai_codex_stale_timeout_floor'
    C_FN = 'cc130_codex_floor_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        return str(self._mod.openai_codex_stale_timeout_floor(fx.get('est_tokens') or 0))

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

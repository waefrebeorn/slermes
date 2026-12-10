'''twin for batch144:_system_prompt_for_hooks.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/conversation_loop.py'
    PY_FN = '_system_prompt_for_hooks'
    C_FN = 'cc144_hooks_prompt_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _od = mod.extract_developer_prompt
        mod.extract_developer_prompt = lambda msgs: fx.get('developer')
        try:
            _r = mod._system_prompt_for_hooks(fx.get('api_kwargs') or {}, fx.get('request_messages'))
            return _r if isinstance(_r, str) else str(_r)
        finally:
            mod.extract_developer_prompt = _od

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

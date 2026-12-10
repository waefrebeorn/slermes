'''twin for batch140:_stored_prompt_matches_runtime.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/conversation_loop.py'
    PY_FN = '_stored_prompt_matches_runtime'
    C_FN = 'cc140_stored_prompt_matches_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types
        _o1 = mod.identity_line_value
        _o2 = mod.runtime_host_value
        _o3 = mod.resolve_agent_cwd
        import agent.user_device_prompt as _udp
        _o4 = _udp.stored_prompt_matches_device
        mod.identity_line_value = lambda prompt, label: (fx.get('identity') or {}).get(label)
        mod.runtime_host_value = lambda prompt, label: (fx.get('host_values') or {}).get(label)
        mod.resolve_agent_cwd = lambda: fx.get('cwd') or ''
        _udp.stored_prompt_matches_device = lambda agent, prompt: bool(fx.get('device_matches'))
        try:
            _agent = _types.SimpleNamespace(model=fx.get('model'), provider=fx.get('provider'),
                                            pass_session_id=bool(fx.get('pass_session_id')), session_id=fx.get('agent_session_id') or '')
            return str(mod._stored_prompt_matches_runtime(_agent, 'prompt'))
        finally:
            mod.identity_line_value = _o1
            mod.runtime_host_value = _o2
            mod.resolve_agent_cwd = _o3
            _udp.stored_prompt_matches_device = _o4

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

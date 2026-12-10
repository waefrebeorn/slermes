'''twin for batch142:_midturn_request_pressure_tokens.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/conversation_loop.py'
    PY_FN = '_midturn_request_pressure_tokens'
    C_FN = 'cc142_midturn_pressure_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types
        import agent.codex_responses_adapter as _adapter
        _o1 = getattr(_adapter, 'estimate_native_responses_preflight_tokens', None)
        def _fake(agent, messages, system_prompt='', tools=None):
            if fx.get('native_raises'):
                raise RuntimeError('boom')
            return fx.get('native')
        _adapter.estimate_native_responses_preflight_tokens = _fake
        _o2 = mod._estimate_tools_tokens_rough
        mod._estimate_tools_tokens_rough = lambda tools: fx.get('tools_tokens') or 0
        try:
            _agent = _types.SimpleNamespace(tools=[object()] if fx.get('has_tools') else None)
            return str(mod._midturn_request_pressure_tokens(_agent, [], '', fx.get('approx_tokens') or 0))
        finally:
            _adapter.estimate_native_responses_preflight_tokens = _o1
            mod._estimate_tools_tokens_rough = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

'''twin for batch142:_ollama_context_limit_error.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/conversation_loop.py'
    PY_FN = '_ollama_context_limit_error'
    C_FN = 'cc142_ollama_ctx_error_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types
        _agent = _types.SimpleNamespace(
            tools=[object()] if fx.get('tools_present') else [],
            _ollama_num_ctx=fx.get('runtime_ctx'), model=fx.get('model'),
            provider='ollama', base_url='http://localhost:11434', session_id='s1')
        _r = mod._ollama_context_limit_error(_agent, fx.get('request_tokens') or 0)
        return _r if isinstance(_r, str) else str(_r)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

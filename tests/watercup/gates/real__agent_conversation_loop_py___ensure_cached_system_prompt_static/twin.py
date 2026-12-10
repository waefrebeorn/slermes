'''twin for batch149:_ensure_cached_system_prompt_static.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/conversation_loop.py'
    PY_FN = '_ensure_cached_system_prompt_static'
    C_FN = 'cc149_ensure_static_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types
        import json as _j
        import agent.system_prompt as _sp
        _o1 = _sp.reconstruct_static_prefix
        _cap = {}
        def _fake(agent, system_message=None, log_label=''):
            _cap['system_message'] = system_message
            _cap['log_label'] = log_label
        _sp.reconstruct_static_prefix = _fake
        try:
            mod._ensure_cached_system_prompt_static(_types.SimpleNamespace(), system_message=fx.get('system_message'))
            return f"{_cap.get('log_label')}|{_j.dumps(_cap.get('system_message'), sort_keys=True)}"
        finally:
            _sp.reconstruct_static_prefix = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

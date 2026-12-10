'''twin for batch188:plan_cache_sections_for_destination.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/agent_runtime_helpers.py'
    PY_FN = 'plan_cache_sections_for_destination'
    C_FN = 'cc188_plan_cache_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types, copy as _copy, json as _j
        import agent.prompt_caching as _pc
        _o1 = mod.blank_cache_policy_stub
        _o2 = mod.anthropic_prompt_cache_policy
        _o3 = mod._direct_native_anthropic_tool_cache_capability
        _o4 = _pc.strip_anthropic_cache_control
        _o5 = _pc.strip_anthropic_tool_cache_control
        _o6 = _pc.build_prompt_cache_plan
        _o7 = _pc.effective_cache_ttl
        _o8 = _pc.envelope_tool_part_cache_markers_supported
        mod.blank_cache_policy_stub = lambda disabled=None: _types.SimpleNamespace()
        mod.anthropic_prompt_cache_policy = lambda stub, **dest: (bool(fx.get('should_cache')), bool(fx.get('native_layout')))
        mod._direct_native_anthropic_tool_cache_capability = lambda stub, **dest: False
        _pc.strip_anthropic_cache_control = lambda msgs: None
        _pc.strip_anthropic_tool_cache_control = lambda tools: _copy.deepcopy(tools)
        _pc.effective_cache_ttl = lambda ttl=None, provider='', model='', base_url='', auto=False: '5m'
        _pc.envelope_tool_part_cache_markers_supported = lambda provider, base_url: False
        _pc.build_prompt_cache_plan = lambda messages, tools, **kw: _types.SimpleNamespace(
            messages=_copy.deepcopy(fx.get('plan_messages')), tools=_copy.deepcopy(fx.get('plan_tools')))
        try:
            _m, _t = mod.plan_cache_sections_for_destination(
                _copy.deepcopy(fx.get('messages') or []), _copy.deepcopy(fx.get('tools')),
                provider='anthropic', base_url='https://api.anthropic.com', api_mode='anthropic', model='claude-x')
            return f"{_j.dumps(_m, sort_keys=True)}|{_j.dumps(_t, sort_keys=True)}"
        finally:
            mod.blank_cache_policy_stub = _o1
            mod.anthropic_prompt_cache_policy = _o2
            mod._direct_native_anthropic_tool_cache_capability = _o3
            _pc.strip_anthropic_cache_control = _o4
            _pc.strip_anthropic_tool_cache_control = _o5
            _pc.build_prompt_cache_plan = _o6
            _pc.effective_cache_ttl = _o7
            _pc.envelope_tool_part_cache_markers_supported = _o8

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

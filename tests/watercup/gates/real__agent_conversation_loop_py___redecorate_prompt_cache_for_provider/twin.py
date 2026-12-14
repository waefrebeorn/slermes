'''twin for batch149:_redecorate_prompt_cache_for_provider.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/conversation_loop.py'
    PY_FN = '_redecorate_prompt_cache_for_provider'
    C_FN = 'cc149_redecorate_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types
        import copy as _copy
        import json as _j
        import agent.prompt_caching as _pc
        _o1 = mod.strip_anthropic_cache_control
        _o2 = mod.strip_anthropic_tool_cache_control
        _o3 = mod._ensure_cached_system_prompt_static
        _o4 = mod.build_prompt_cache_plan
        _o5 = mod.effective_cache_ttl
        _o6 = _pc.envelope_tool_part_cache_markers_supported
        mod.strip_anthropic_cache_control = lambda msgs: None
        mod.strip_anthropic_tool_cache_control = lambda tools: _copy.deepcopy(fx.get('strip_tools'))
        mod._ensure_cached_system_prompt_static = lambda agent, system_message=None: None
        mod.build_prompt_cache_plan = lambda messages, tools, **kw: _types.SimpleNamespace(
            messages=_copy.deepcopy(fx.get('plan_messages')), tools=_copy.deepcopy(fx.get('plan_tools')))
        mod.effective_cache_ttl = lambda *a, **k: fx.get('cache_ttl', '5m')
        _pc.envelope_tool_part_cache_markers_supported = lambda *a: False
        def _rebase(prepared, messages):
            _p = _copy.deepcopy(prepared)
            _p['messages'] = _copy.deepcopy(fx.get('rebase_messages'))
            return _p
        _completions = _types.SimpleNamespace(rebase_prepared_request=_rebase if fx.get('has_rebase') else None)
        _agent = _types.SimpleNamespace(
            provider=fx.get('provider'), model=fx.get('model'),
            _use_prompt_caching=bool(fx.get('use_caching')),
            _use_native_cache_layout=False, _cache_ttl='5m', _cache_ttl_auto=False,
            _cached_system_prompt_static=fx.get('cached_static'), _cached_system_prompt=fx.get('cached_prompt'),
            base_url='https://x', tools=fx.get('agent_tools') or [],
            _direct_native_anthropic_tool_cache_capability=lambda: False,
            client=_types.SimpleNamespace(chat=_types.SimpleNamespace(completions=_completions)))
        try:
            _msgs, _prep, _tools = mod._redecorate_prompt_cache_for_provider(
                _agent, _copy.deepcopy(fx.get('api_messages') or []),
                system_message={'role': 'system', 'content': 'S'},
                moa_prepared=_copy.deepcopy(fx.get('prepared')),
                tools_for_api=_copy.deepcopy(fx.get('tools_for_api')))
            return f"{_j.dumps(_msgs, sort_keys=True)}|{_j.dumps(_prep, sort_keys=True)}|{_j.dumps(_tools, sort_keys=True)}"
        finally:
            mod.strip_anthropic_cache_control = _o1
            mod.strip_anthropic_tool_cache_control = _o2
            mod._ensure_cached_system_prompt_static = _o3
            mod.build_prompt_cache_plan = _o4
            mod.effective_cache_ttl = _o5
            _pc.envelope_tool_part_cache_markers_supported = _o6

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

'''twin for batch382:_replan_synchronous_cache_sections.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/auxiliary_client.py'
    PY_FN = '_replan_synchronous_cache_sections'
    C_FN = 'cc382_replan_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy, json as _j, types as _types
        import agent.agent_runtime_helpers as _arh
        import agent.prompt_caching as _pc
        _captured = {}
        _o1 = getattr(_arh, 'configured_cache_ttl', None)
        _o2 = getattr(_arh, 'plan_cache_sections_for_destination', None)
        _o3 = getattr(_pc, 'is_one_shot_request', None)
        if _o1 is not None:
            _arh.configured_cache_ttl = lambda: fx.get('ttl') or ''
        if _o2 is not None:
            def _plan(messages, tools, **kw):
                _captured['call'] = {'messages': messages, 'tools': tools, **kw}
                return _copy.deepcopy(fx.get('planned'))
            _arh.plan_cache_sections_for_destination = _plan
        if _o3 is not None:
            _pc.is_one_shot_request = lambda messages, tools: bool(fx.get('one_shot'))
        _dest = _types.SimpleNamespace(provider=fx.get('provider') or '', base_url=fx.get('base_url') or '', api_mode=fx.get('api_mode'), model=fx.get('model'))
        try:
            _r = mod._replan_synchronous_cache_sections(_copy.deepcopy(fx.get('messages') or []), _copy.deepcopy(fx.get('tools')), destination=_dest)
            return f"{_j.dumps([_captured.get('call')], sort_keys=True)}|{_j.dumps(_r, sort_keys=True)}"
        finally:
            if _o1 is not None:
                _arh.configured_cache_ttl = _o1
            if _o2 is not None:
                _arh.plan_cache_sections_for_destination = _o2
            if _o3 is not None:
                _pc.is_one_shot_request = _o3

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

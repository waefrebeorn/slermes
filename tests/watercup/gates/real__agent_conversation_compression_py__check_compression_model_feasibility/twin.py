'''twin for batch164:check_compression_model_feasibility.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/conversation_compression.py'
    PY_FN = 'check_compression_model_feasibility'
    C_FN = 'cc164_feasibility_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types
        import copy as _copy
        import agent.auxiliary_client as _ac
        import agent.model_metadata as _mm
        _client = _types.SimpleNamespace(base_url=fx.get('base_url'), api_key='k') if fx.get('client_present') else None
        _fb_client = _types.SimpleNamespace(base_url=fx.get('base_url'), api_key='k') if fx.get('fb_client') else None
        _o1 = _ac._resolve_task_provider_model
        _o2 = _ac.get_text_auxiliary_client
        _o3 = _ac._try_configured_fallback_for_unavailable_client
        _o4 = _mm.get_model_context_length
        _o5 = getattr(_mm, 'MINIMUM_CONTEXT_LENGTH', None)
        def _resolve(task):
            if fx.get('resolve_raises'):
                raise RuntimeError('boom')
            return (fx.get('cfg_provider'), None, None, None, None)
        _ac._resolve_task_provider_model = _resolve
        _ac.get_text_auxiliary_client = lambda task, main_runtime=None: (_client, fx.get('aux_model'))
        _ac._try_configured_fallback_for_unavailable_client = lambda task, prov: (_fb_client, fx.get('fb_model'), fx.get('fb_label') or '')
        _mm.get_model_context_length = lambda *a, **k: fx.get('aux_context')
        _mm.MINIMUM_CONTEXT_LENGTH = fx.get('min_ctx') or 0
        _o6 = mod._emit_feasibility_notice
        _o7 = mod._configured_compression_context_length
        _o8 = mod._aux_inherits_main_route
        _o9 = mod._configured_custom_providers
        _o10 = mod._lower_threshold_to_aux_context
        _cap = {}
        mod._emit_feasibility_notice = lambda agent, msg: _cap.update(notice=msg)
        mod._configured_compression_context_length = lambda agent: fx.get('cfg_ctx')
        mod._aux_inherits_main_route = lambda agent, model, base_url: bool(fx.get('inherits'))
        mod._configured_custom_providers = lambda agent: []
        mod._lower_threshold_to_aux_context = lambda agent, aux_model=None, aux_context=None, aux_provider=None, aux_base_url=None: _cap.update(lowered=(aux_model, aux_provider, aux_base_url))
        _agent = _types.SimpleNamespace(
            compression_enabled=bool(fx.get('enabled')), provider='mainprov',
            _current_main_runtime=lambda: None,
            context_compressor=_types.SimpleNamespace(context_length=fx.get('main_ctx') or 0, threshold_tokens=fx.get('threshold') or 0),
            _last_feasibility_notice='OLD' if fx.get('notice_present') else None,
            _compression_warning='WOLD')
        try:
            mod.check_compression_model_feasibility(_agent)
            if 'notice' in _cap:
                return f"notice|{_cap['notice']}"
            if 'lowered' in _cap:
                _m, _p, _b = _cap['lowered']
                return f"lowered|{_m}|{_p}|{_b}"
            if fx.get('notice_present'):
                return f"cleared|{_agent._last_feasibility_notice}|{_agent._compression_warning}"
            return 'ok|'
        finally:
            _ac._resolve_task_provider_model = _o1
            _ac.get_text_auxiliary_client = _o2
            _ac._try_configured_fallback_for_unavailable_client = _o3
            _mm.get_model_context_length = _o4
            _mm.MINIMUM_CONTEXT_LENGTH = _o5
            mod._emit_feasibility_notice = _o6
            mod._configured_compression_context_length = _o7
            mod._aux_inherits_main_route = _o8
            mod._configured_custom_providers = _o9
            mod._lower_threshold_to_aux_context = _o10

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

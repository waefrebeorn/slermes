'''twin for batch145:_apply_context_engine_selection.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/conversation_loop.py'
    PY_FN = '_apply_context_engine_selection'
    C_FN = 'cc145_apply_selection_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        import json as _j
        import types as _types
        _o1 = mod._engine_overrides_hook
        _o2 = mod.without_persistence_fields
        mod._engine_overrides_hook = lambda engine, name: bool(fx.get('overrides'))
        def _strip(m):
            return {k: v for k, v in m.items() if k not in (fx.get('persist_fields') or [])}
        mod.without_persistence_fields = _strip
        class _Eng:
            context_length = 8000
            def select_context(self, api_messages, conversation_messages=None, incoming_message=None, budget_tokens=0):
                if fx.get('raises'):
                    raise RuntimeError('boom')
                return _copy.deepcopy(fx.get('selected'))
        _agent = _types.SimpleNamespace(context_compressor=_Eng(), session_id='s1')
        _logger = _types.SimpleNamespace(warning=lambda *a, **k: None)
        try:
            _r = mod._apply_context_engine_selection(_agent, _copy.deepcopy(fx.get('api_messages') or []),
                                                     _copy.deepcopy(fx.get('api_messages') or []), None, logger=_logger)
            return _j.dumps(_r, sort_keys=True)
        finally:
            mod._engine_overrides_hook = _o1
            mod.without_persistence_fields = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

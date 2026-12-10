'''twin for batch145:_notify_context_engine_turn_complete.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/conversation_loop.py'
    PY_FN = '_notify_context_engine_turn_complete'
    C_FN = 'cc145_notify_turn_complete_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types
        import copy as _copy
        import json as _j
        _o1 = mod._engine_overrides_hook
        mod._engine_overrides_hook = lambda engine, name: bool(fx.get('overrides'))
        _calls = []
        class _Eng:
            def on_turn_complete(self, messages, usage=None, **meta):
                _calls.append((messages, usage, meta))
                if fx.get('raises'):
                    raise RuntimeError('boom')
        _warned = []
        _agent = _types.SimpleNamespace(context_compressor=_Eng(), session_id='s1')
        _logger = _types.SimpleNamespace(warning=lambda *a, **k: _warned.append(True))
        try:
            mod._notify_context_engine_turn_complete(_agent, _copy.deepcopy(fx.get('messages') or []),
                                                     usage=_copy.deepcopy(fx.get('usage')), logger=_logger,
                                                     **(fx.get('meta') or {}))
            if _calls:
                _m, _u, _meta = _calls[0]
                return f"True|{_j.dumps(_m, sort_keys=True)}|{_j.dumps(_u, sort_keys=True)}|{_j.dumps(_meta, sort_keys=True)}|{bool(_warned)}"
            return f"False|{_j.dumps(fx.get('messages') or [], sort_keys=True)}|{_j.dumps(fx.get('usage'), sort_keys=True)}|{_j.dumps(fx.get('meta') or {}, sort_keys=True)}|{bool(_warned)}"
        finally:
            mod._engine_overrides_hook = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

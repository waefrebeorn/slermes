'''twin for batch156:_adopt_live_compression_child.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/conversation_compression.py'
    PY_FN = '_adopt_live_compression_child'
    C_FN = 'cc156_adopt_child_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types
        import copy as _copy
        import json as _j
        _o1 = mod._rebind_session_context
        _o2 = mod._hand_off_metrics_segment
        mod._rebind_session_context = lambda sid: None
        mod._hand_off_metrics_segment = lambda a, b: None
        import agent.conversation_loop as _cl
        _o3 = _cl._stored_prompt_matches_runtime
        _cl._stored_prompt_matches_runtime = lambda agent, prompt: bool(fx.get('matches'))
        _tips = [fx.get('tip'), fx.get('tip2')]
        def _tip(sid):
            return _tips.pop(0) if _tips else fx.get('tip2')
        _store = None
        if fx.get('store_present'):
            _child = fx.get('child')
            _store = _types.SimpleNamespace(
                lineage=_types.SimpleNamespace(tip=lambda sid: _tip(sid)),
                sessions={'child1': _types.SimpleNamespace(ended_at=(_child or {}).get('ended_at'),
                                                           system_prompt=(_child or {}).get('system_prompt'))} if _child else {},
                messages=None)
            mod._read_conversation = lambda store, sid: _copy.deepcopy(fx.get('recovered'))
            _o4 = mod._read_conversation
        _agent = _types.SimpleNamespace(context_compressor=_types.SimpleNamespace(), session_id='parent1', _cached_system_prompt='OLD',
                                        _last_flushed_db_idx=-1, _flushed_db_message_session_id=None,
                                        _flushed_db_message_ids=set())
        class _DB:
            def get_compression_tip(self, sid):
                return _tip(sid)
            def get_session(self, sid):
                return _copy.deepcopy(fx.get('child'))
            def get_messages_as_conversation(self, sid):
                return _copy.deepcopy(fx.get('recovered'))
        _db = _DB()
        if not fx.get('has_resolver'):
            _db.get_compression_tip = None
        if not fx.get('has_row'):
            _db.get_session = None
        if not fx.get('has_loader'):
            _db.get_messages_as_conversation = None
        _o_rc = mod._read_conversation
        try:
            _r = mod._adopt_live_compression_child(_agent, _db, 'parent1', _store)
            return f"{_j.dumps(_r, sort_keys=True)}|{_agent.session_id}|{_agent._cached_system_prompt}|{_agent._last_flushed_db_idx}|{_agent._flushed_db_message_session_id}|{len(_agent._flushed_db_message_ids)}"
        finally:
            mod._rebind_session_context = _o1
            mod._hand_off_metrics_segment = _o2
            _cl._stored_prompt_matches_runtime = _o3
            mod._read_conversation = _o_rc

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

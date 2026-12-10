'''twin for batch150:_restore_or_build_system_prompt.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/conversation_loop.py'
    PY_FN = '_restore_or_build_system_prompt'
    C_FN = 'cc150_restore_or_build_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types
        import copy as _copy
        _calls = []
        def _rec(name, ret=None):
            def _f(*a, **k):
                _calls.append(name)
                return ret
            return _f
        _saves = {}
        for _nm, _ret in [('_stored_prompt_matches_runtime', bool(fx.get('matches'))),
                          ('_bot_chat_prompt_stale', bool(fx.get('bot_stale'))),
                          ('requested_epoch', fx.get('epoch')),
                          ('_refresh_bot_chat_tools', None),
                          ('record_cache_break', None),
                          ('stage_surface_switch_note', bool(fx.get('announced'))),
                          ('_persist_system_prompt', None),
                          ('stamp_prompt_epoch', None),
                          ('stored_prompt_refresh_epoch', fx.get('refresh_epoch')),
                          ('_restore_pinned_tools', fx.get('pinned_result')),
                          ('rebuild_for_refresh', None),
                          ('note_inert_pinned_tools', None),
                          ('record_prompt_rebuild', None)]:
            _saves[_nm] = getattr(mod, _nm)
            if _nm == 'stamp_prompt_epoch':
                def _stamp(agent, ep, _c=_calls):
                    _c.append(f'stamp:{ep}')
                setattr(mod, _nm, _stamp)
            elif _nm == 'stage_surface_switch_note':
                def _stage(agent, prompt, hist=None, _c=_calls):
                    _c.append('stage')
                    return bool(fx.get('announced'))
                setattr(mod, _nm, _stage)
            elif _nm == 'record_cache_break':
                def _rcb(agent, why, _c=_calls):
                    _c.append('record_cache_break')
                setattr(mod, _nm, _rcb)
            elif _nm == '_restore_pinned_tools':
                def _pin(agent, row, _c=_calls):
                    _c.append('pinned')
                    return fx.get('pinned_result')
                setattr(mod, _nm, _pin)
            else:
                _tok = {'_refresh_bot_chat_tools': 'bot_tools', 'rebuild_for_refresh': 'rebuild_refresh',
                        'note_inert_pinned_tools': 'note_inert', 'record_prompt_rebuild': 'record_rebuild',
                        '_persist_system_prompt': 'persist'}.get(_nm)
                setattr(mod, _nm, _rec(_tok, _ret) if _tok else (lambda *a, _r=_ret, **k: _r))
        import agent.agent_init_session as _ais
        import agent.prompt_builder as _pb
        import agent.system_prompt as _sp
        import hermes_cli.lifecycle as _lc
        import agent.credits_tracker as _ct
        _o_iface = _ais.agent_interface
        _o_clear = _pb.clear_skills_system_prompt_cache
        _o_rps = _sp.restore_plugin_prompt_sections
        _o_recon = _sp.reconstruct_static_prefix
        _o_hook = _lc.invoke_hook
        _o_seed = _ct.seed_credits_at_session_start
        def _iface(agent):
            if fx.get('db_raises'):
                raise RuntimeError('db boom')
            if not fx.get('store_present'):
                return None
            _recs = {}
            if fx.get('record_present'):
                _recs['s1'] = _types.SimpleNamespace(system_prompt=fx.get('row_prompt'),
                                                     tool_pin=fx.get('tool_pin'), model_config={})
            return _types.SimpleNamespace(sessions=_recs)
        _ais.agent_interface = _iface
        _pb.clear_skills_system_prompt_cache = _rec('clear_skills')
        _sp.restore_plugin_prompt_sections = _rec('restore_sections')
        _sp.reconstruct_static_prefix = _rec('reconstruct')
        def _hook(name, **k):
            _calls.append('hook')
            if fx.get('hook_raises'):
                raise RuntimeError('hook boom')
        _lc.invoke_hook = _hook
        def _seed(agent):
            _calls.append('seed')
            if fx.get('seed_raises'):
                raise RuntimeError('seed boom')
        _ct.seed_credits_at_session_start = _seed
        _db = None
        if fx.get('db_present'):
            _db = _types.SimpleNamespace(get_session=lambda sid: _copy.deepcopy(fx.get('row')))
        _agent = _types.SimpleNamespace(
            _session_db=_db, session_id='s1', model='m1', platform='cli',
            _persist_disabled=bool(fx.get('persist_disabled')), _cached_system_prompt='OLD',
            _session_title_hint=None, _build_system_prompt=lambda sm: fx.get('built') or 'BUILT')
        try:
            mod._restore_or_build_system_prompt(_agent, {'role': 'system', 'content': 'S'},
                                                [{'role': 'user', 'content': 'q'}] if fx.get('history_present') else [])
            _build_seen = 'build' in _calls
            _calls = [c for c in _calls if c != 'build']
            if _build_seen:
                _idx = _calls.index('bot_tools') + 1 if 'bot_tools' in _calls else 0
                _calls.insert(_idx, 'build')
            return f"{_agent._cached_system_prompt}|{_agent._session_title_hint}|{','.join(_calls)}"
        finally:
            for _nm, _v in _saves.items():
                setattr(mod, _nm, _v)
            _ais.agent_interface = _o_iface
            _pb.clear_skills_system_prompt_cache = _o_clear
            _sp.restore_plugin_prompt_sections = _o_rps
            _sp.reconstruct_static_prefix = _o_recon
            _lc.invoke_hook = _o_hook
            _ct.seed_credits_at_session_start = _o_seed

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

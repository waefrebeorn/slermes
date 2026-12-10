'''twin for batch223:_run_llm_review.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/curator.py'
    PY_FN = '_run_llm_review'
    C_FN = 'cc223_run_llm_review_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy, json as _j, sys as _sys, types as _types
        _cap = {}
        class _FakeAgent:
            def __init__(self, **kw):
                if fx.get('agent_error'):
                    raise RuntimeError(fx.get('agent_error'))
                _cap['kwargs'] = kw
                _cap['closed'] = False
                self._session_messages = _copy.deepcopy(fx.get('session_messages') or [])
            def run_conversation(self, user_message=None):
                return _copy.deepcopy(fx.get('conv_result'))
            def close(self):
                _cap['closed'] = True
        _o1 = mod._resolve_review_provider
        mod._resolve_review_provider = lambda: (_copy.deepcopy(fx.get('rp') or {}),
                                                fx.get('model_name'), fx.get('provider'),
                                                _copy.deepcopy(fx.get('overrides') or {}))
        import hermes_constants as _hc
        import agent.conversation_compression_checkpoint as _ccc
        _o2 = getattr(_hc, 'resolve_reasoning_config', None)
        _o3 = getattr(_ccc, 'checkpoint_required_from_config', None)
        if _o2 is not None:
            _hc.resolve_reasoning_config = lambda cfg, model: _copy.deepcopy(fx.get('reasoning'))
        if _o3 is not None:
            _ccc.checkpoint_required_from_config = lambda: bool(fx.get('checkpoint'))
        _had_ra = 'run_agent' in _sys.modules
        _o_ra = _sys.modules.get('run_agent')
        _ra = _types.ModuleType('run_agent')
        if fx.get('import_fails'):
            _ra.__getattr__ = lambda name: (_ for _ in ()).throw(ImportError(fx.get('import_msg') or 'boom'))
            class _BadMod(_types.ModuleType):
                def __getattr__(self, name):
                    raise ImportError(fx.get('import_msg') or 'boom')
            _ra = _BadMod('run_agent')
        else:
            _ra.AIAgent = _FakeAgent
        _sys.modules['run_agent'] = _ra
        try:
            _r = mod._run_llm_review('prompt')
            _kw = _cap.get('kwargs') or {}
            _kwr = {k: _kw.get(k) for k in ('model', 'provider', 'api_key', 'base_url', 'api_mode',
                     'credential_pool', 'request_overrides', 'acp_command', 'acp_args',
                     'reasoning_config', 'enabled_toolsets', 'max_iterations', 'quiet_mode',
                     'platform', 'skip_context_files', 'skip_memory', 'memory_agent_context') if k in _kw}
            return f"{_j.dumps(_r, sort_keys=True)}|{_j.dumps(_kwr, sort_keys=True, default=str)}|{bool(_cap.get('closed'))}"
        finally:
            mod._resolve_review_provider = _o1
            if _o2 is not None:
                _hc.resolve_reasoning_config = _o2
            if _o3 is not None:
                _ccc.checkpoint_required_from_config = _o3
            if _had_ra:
                _sys.modules['run_agent'] = _o_ra
            else:
                _sys.modules.pop('run_agent', None)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

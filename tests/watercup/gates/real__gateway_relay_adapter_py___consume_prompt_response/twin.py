'''twin for batch265:RelayAdapter._consume_prompt_response.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/relay/adapter.py'
    PY_FN = 'RelayAdapter._consume_prompt_response'
    C_FN = 'cc265_consume_prompt_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types, copy as _copy, sys as _sys, asyncio as _asyncio, json as _j
        _Sub = type('Sub', (mod.RelayAdapter,), {})
        _obj = _Sub.__new__(_Sub)
        _acks = []
        _obj._send_lifecycle_ack = lambda chat_id, text, meta: _acks.append([chat_id, text, meta])
        _logs = []
        class _L:
            def _rec(self, name, fmt, *a):
                _logs.append([fmt, *[str(x) if not isinstance(x, str) else x for x in a]])
            def debug(self, fmt, *a, **k):
                self._rec('debug', fmt, *a)
            def info(self, fmt, *a, **k):
                self._rec('info', fmt, *a)
            def warning(self, fmt, *a, **k):
                self._rec('warning', fmt, *a)
            def __getattr__(self, name):
                return lambda *a, **k: None
        _oL = getattr(mod, 'logger', None)
        mod.logger = _L()
        _obj._prompt_owner_nonce = fx.get('nonce') or ''
        _obj._resolved_prompts = {fx.get('prompt_id'): 0.0} if fx.get('resolved') else {}
        _obj._pending_prompts = {}
        if fx.get('pending_kind') is not None:
            _obj._pending_prompts[fx.get('prompt_id') or ''] = {'kind': fx.get('pending_kind'), 'chat_id': fx.get('pending_chat_id') or ''}
        _noted = []
        _obj._note_prompt_resolved = lambda pid: _noted.append(pid)
        def _pop(pid):
            if fx.get('state_expired'):
                return None
            return {'kind': fx.get('pending_kind'), 'chat_id': fx.get('pending_chat_id') or ''}
        _obj._pop_prompt = _pop
        _hcalls = []
        _saved_pr = _sys.modules.get('gateway.relay.prompt_resolvers')
        _fake_pr = _types.ModuleType('gateway.relay.prompt_resolvers')
        _fake_pr.prompt_actor = lambda self_, event: fx.get('actor')
        def _refusal(pending, actor, option_id):
            return fx.get('refusal')
        _fake_pr.prompt_refusal = _refusal
        async def _handler(self_, state, option_id, chat_id, meta):
            _hcalls.append([state.get('kind'), state, option_id, chat_id, meta])
            if fx.get('handler_raises'):
                raise RuntimeError('boom')
        _fake_pr.PROMPT_RESOLVERS = ({fx.get('pending_kind'): _handler} if fx.get('handler_present') else {})
        _sys.modules['gateway.relay.prompt_resolvers'] = _fake_pr
        _ot = getattr(mod, 't', None)
        if _ot is not None:
            mod.t = lambda key, **kw: fx.get('translated') or key
        _ev = _types.SimpleNamespace(
            prompt_response=_copy.deepcopy(fx.get('pr')),
            source=_types.SimpleNamespace(chat_id=fx.get('source_chat_id') or '', thread_id=fx.get('thread_id')))
        try:
            _r = _asyncio.run(_obj._consume_prompt_response(_ev))
            return f"{_r}|{_j.dumps(_logs, sort_keys=True)}|{_j.dumps(_acks, sort_keys=True)}|{_j.dumps(_hcalls, sort_keys=True)}|{_j.dumps(_noted, sort_keys=True)}"
        finally:
            if _oL is not None:
                mod.logger = _oL
            if _ot is not None:
                mod.t = _ot
            if _saved_pr is None:
                _sys.modules.pop('gateway.relay.prompt_resolvers', None)
            else:
                _sys.modules['gateway.relay.prompt_resolvers'] = _saved_pr

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

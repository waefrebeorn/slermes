'''twin for batch256:_bind_api_server_session.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/platforms/api_server.py'
    PY_FN = '_bind_api_server_session'
    C_FN = 'cc256_bind_session_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import sys as _sys, types as _types, json as _j
        _Sub = type('Sub', (mod.APIServerAdapter,), {})
        _obj = _Sub.__new__(_Sub)
        _captured = {}
        def _set_session_vars(**kw):
            _captured.update(kw)
            return 'TOKENS'
        _saved = _sys.modules.get('gateway.session_context')
        _fake = _types.ModuleType('gateway.session_context')
        _fake.set_session_vars = _set_session_vars
        _sys.modules['gateway.session_context'] = _fake
        try:
            _obj._bind_api_server_session(
                chat_id=fx.get('chat_id') or '', session_key=fx.get('session_key') or '',
                session_id=fx.get('session_id') or '', profile=fx.get('profile') or '',
                session_history_delivery=fx.get('session_history_delivery') or '')
            return _j.dumps(_captured, sort_keys=True)
        finally:
            if _saved is None:
                _sys.modules.pop('gateway.session_context', None)
            else:
                _sys.modules['gateway.session_context'] = _saved

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

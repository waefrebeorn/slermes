'''twin for batch267:RelayAdapter._stamp_slack_session_thread.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/relay/adapter.py'
    PY_FN = 'RelayAdapter._stamp_slack_session_thread'
    C_FN = 'cc267_stamp_session_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types, copy as _copy
        _Sub = type('Sub', (mod.RelayAdapter,), {})
        _obj = _Sub.__new__(_Sub)
        import json as _j
        _obj._effective_reply_in_thread = lambda: bool(fx.get('reply_in_thread'))
        _obj._dm_top_level_threads_as_sessions = lambda: bool(fx.get('dm_threads'))
        class _Src:
            def __init__(self):
                self.platform = fx.get('platform')
                self.thread_id = fx.get('thread_id')
                self.message_id = fx.get('source_message_id')
                self.chat_id = fx.get('source_chat_id')
            def __setattr__(self, name, value):
                if name == 'thread_id' and fx.get('stamp_raises'):
                    raise RuntimeError('boom')
                object.__setattr__(self, name, value)
        _src = _Src() if fx.get('has_source') else None
        _ev = _types.SimpleNamespace(source=_src, message_id=fx.get('event_message_id'))
        _logs = []
        class _L:
            def debug(self, fmt, *a, **k):
                _logs.append([fmt])
            def __getattr__(self, name):
                return lambda *a, **k: None
        _oL = getattr(mod, 'logger', None)
        mod.logger = _L()
        try:
            _obj._stamp_slack_session_thread(_ev)
            _final = _src.thread_id if _src is not None else None
            return f"{_final if _final is not None else 'None'}|{_j.dumps(_logs, sort_keys=True)}"
        finally:
            if _oL is not None:
                mod.logger = _oL

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

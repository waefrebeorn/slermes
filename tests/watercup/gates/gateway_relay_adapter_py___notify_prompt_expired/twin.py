'''twin for batch265:RelayAdapter._notify_prompt_expired.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/relay/adapter.py'
    PY_FN = 'RelayAdapter._notify_prompt_expired'
    C_FN = 'cc265_notify_expired_json'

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
        _ot = getattr(mod, 't', None)
        if _ot is not None:
            mod.t = lambda key, **kw: fx.get('translated') or key
        _ev = _types.SimpleNamespace(source=_types.SimpleNamespace(chat_id=fx.get('source_chat_id') or '', thread_id=fx.get('thread_id')))
        try:
            _asyncio.run(_obj._notify_prompt_expired(_ev))
            return _j.dumps(_acks, sort_keys=True)
        finally:
            if _oL is not None:
                mod.logger = _oL
            if _ot is not None:
                mod.t = _ot

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

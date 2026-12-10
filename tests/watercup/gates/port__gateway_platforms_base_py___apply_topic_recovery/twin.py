'''twin for batch241:_apply_topic_recovery.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/platforms/base.py'
    PY_FN = '_apply_topic_recovery'
    C_FN = 'cc241_topic_recovery_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _Sub = type('Sub', (mod.BasePlatformAdapter,), {
            'connect': lambda self: None,
            'disconnect': lambda self: None,
            'get_chat_info': lambda self, *a, **k: None,
            'send': lambda self, *a, **k: None,
        })
        _obj = _Sub.__new__(_Sub)
        import copy as _copy, json as _j, types as _types
        import gateway.session_identity as _si
        _calls = []
        def _recover(source):
            if fx.get('hook_raises'):
                raise RuntimeError('boom')
            return _copy.deepcopy(fx.get('hook_result'))
        if fx.get('has_hook'):
            _obj._topic_recovery_fn = _recover
        _o1 = getattr(_si, 'replace_source', None)
        def _replace(source, thread_id=None):
            _calls.append([thread_id])
            if fx.get('replace_raises'):
                raise RuntimeError('boom2')
            return _types.SimpleNamespace(thread_id=thread_id)
        if _o1 is not None:
            _si.replace_source = _replace
        _logs = []
        class _L:
            def debug(self, fmt, *a, **k):
                _logs.append([fmt, sorted(k.keys())])
            def __getattr__(self, name):
                return lambda *a, **k: None
        _o2 = getattr(mod, 'logger', None)
        mod.logger = _L()
        _src = _types.SimpleNamespace(thread_id=_copy.deepcopy(fx.get('thread_id'))) if fx.get('has_source') else None
        _ev = _types.SimpleNamespace(source=_src)
        try:
            _obj._apply_topic_recovery(_ev)
            _final = _ev.source.thread_id if _ev.source is not None else None
            return f"{_j.dumps(_calls, sort_keys=True)}|{str(_final)}|{_j.dumps(_logs, sort_keys=True)}"
        finally:
            if _o1 is not None:
                _si.replace_source = _o1
            if _o2 is not None:
                mod.logger = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

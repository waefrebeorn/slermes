'''twin for batch238:_write_runtime_status_safe.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/platforms/base.py'
    PY_FN = '_write_runtime_status_safe'
    C_FN = 'cc238_write_status_json'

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
        import gateway.status as _gs
        _obj.platform = _types.SimpleNamespace(value=fx.get('platform_value') or '')
        _obj._runtime_status_platform_key = fx.get('status_key')
        _obj._status_write_logged = {tuple(x) for x in (fx.get('logged') or [])}
        _calls = []
        def _pub(platform=None, **kw):
            _calls.append([platform, _copy.deepcopy(kw)])
            if fx.get('publish_raises'):
                raise RuntimeError(fx.get('exc_msg') or 'boom')
        _o1 = getattr(_gs, 'publish_runtime_status', None)
        _gs.publish_runtime_status = _pub
        _logs = []
        class _L:
            def warning(self, fmt, *a):
                _logs.append(['warning', fmt, *a])
            def debug(self, fmt, *a):
                _logs.append(['debug', fmt, *a])
            def __getattr__(self, name):
                return lambda *a, **k: None
        _o2 = getattr(mod, 'logger', None)
        mod.logger = _L()
        try:
            _obj._write_runtime_status_safe(fx.get('context') or '', **_copy.deepcopy(fx.get('kwargs') or {}))
            _logged = sorted([list(x) for x in _obj._status_write_logged])
            return f"{_j.dumps(_calls, sort_keys=True)}|{_j.dumps(_logs, sort_keys=True)}|{_j.dumps(_logged, sort_keys=True)}"
        finally:
            if _o1 is not None:
                _gs.publish_runtime_status = _o1
            if _o2 is not None:
                mod.logger = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

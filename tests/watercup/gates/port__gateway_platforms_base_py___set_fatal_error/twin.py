'''twin for batch238:_set_fatal_error.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/platforms/base.py'
    PY_FN = '_set_fatal_error'
    C_FN = 'cc238_set_fatal_json'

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
        import json as _j
        _writes = []
        _obj._write_runtime_status_safe = lambda context, **kw: _writes.append([context, kw])
        _obj._running = fx.get('running_before')
        _obj._set_fatal_error(fx.get('code') or '', fx.get('message') or '', retryable=fx.get('retryable'))
        _state = {'_running': _obj._running, '_fatal_error_code': _obj._fatal_error_code,
                  '_fatal_error_message': _obj._fatal_error_message,
                  '_fatal_error_retryable': _obj._fatal_error_retryable}
        return f"{_j.dumps(_state, sort_keys=True)}|{_j.dumps(_writes, sort_keys=True)}"

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

'''twin for batch417:_mark_degraded.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/platforms/base.py'
    PY_FN = '_mark_degraded'
    C_FN = 'cc417_mark_degraded_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import json as _j
        _captured = {}
        _Sub = type('_Sub', (mod.BasePlatformAdapter,), {
            'connect': lambda self: None, 'disconnect': lambda self: None,
            'get_chat_info': lambda self, cid: {}, 'send': lambda self, *a, **kw: None,
            'DEGRADED_STATUS_CODE': fx.get('code') or '',
            'DEGRADED_STATUS_MESSAGE': fx.get('message') or '',
            '_write_runtime_status_safe': lambda self, status, **kw: _captured.update({'status': status, **kw}),
        })
        _self = _Sub.__new__(_Sub)
        _self._mark_degraded()
        return _j.dumps([_captured], sort_keys=True)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

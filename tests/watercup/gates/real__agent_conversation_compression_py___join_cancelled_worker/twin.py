'''twin for batch163:_join_cancelled_worker.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/conversation_compression.py'
    PY_FN = '_join_cancelled_worker'
    C_FN = 'cc163_join_worker_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import concurrent.futures as _cf
        _cap = {}
        class _Fut:
            def result(self, timeout=None):
                _cap['timeout'] = timeout
                _o = fx.get('outcome')
                if _o == 'ok':
                    return 'done'
                if _o in ('timeout_done', 'timeout_notdone'):
                    raise _cf.TimeoutError('slow')
                if _o == 'cancelled':
                    raise _cf.CancelledError()
                raise RuntimeError('worker boom')
            def done(self):
                return fx.get('outcome') == 'timeout_done'
        _r = mod._join_cancelled_worker(_Fut(), fx.get('grace'))
        return f"{_r}|{_cap.get('timeout')}"

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

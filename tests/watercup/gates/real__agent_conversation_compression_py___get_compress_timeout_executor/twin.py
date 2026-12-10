'''twin for batch163:_get_compress_timeout_executor.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/conversation_compression.py'
    PY_FN = '_get_compress_timeout_executor'
    C_FN = 'cc163_timeout_executor_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import agent.daemon_pool as _dp
        _o1 = mod._compress_timeout_executor
        _o2 = _dp.DaemonThreadPoolExecutor
        _o3 = mod._COMPRESS_EXECUTOR_MAX_WORKERS
        _cap = {}
        class _FakePool:
            def __init__(self, max_workers=None, thread_name_prefix=None):
                _cap['max_workers'] = max_workers
                _cap['prefix'] = thread_name_prefix
        _dp.DaemonThreadPoolExecutor = _FakePool
        mod._COMPRESS_EXECUTOR_MAX_WORKERS = fx.get('max_workers') or 0
        _sentinel = object()
        mod._compress_timeout_executor = _sentinel if fx.get('existing') else None
        try:
            _r = mod._get_compress_timeout_executor()
            if _r is _sentinel:
                return 'existing'
            return f"created|{_cap.get('max_workers')}|{_cap.get('prefix')}"
        finally:
            mod._compress_timeout_executor = _o1
            _dp.DaemonThreadPoolExecutor = _o2
            mod._COMPRESS_EXECUTOR_MAX_WORKERS = _o3

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

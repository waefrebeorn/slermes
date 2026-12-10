'''twin for batch162:_try_admit_compression_job.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/conversation_compression.py'
    PY_FN = '_try_admit_compression_job'
    C_FN = 'cc162_try_admit_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _oc = mod._compress_admitted_count
        _om = mod._COMPRESS_EXECUTOR_MAX_WORKERS
        mod._compress_admitted_count = fx.get('count') or 0
        mod._COMPRESS_EXECUTOR_MAX_WORKERS = fx.get('max_workers') or 0
        try:
            _r = mod._try_admit_compression_job()
            return f"{_r}|{mod._compress_admitted_count}"
        finally:
            mod._compress_admitted_count = _oc
            mod._COMPRESS_EXECUTOR_MAX_WORKERS = _om

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

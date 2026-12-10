'''twin for batch162:_release_compression_admission.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/conversation_compression.py'
    PY_FN = '_release_compression_admission'
    C_FN = 'cc162_release_admission_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _oc = mod._compress_admitted_count
        mod._compress_admitted_count = fx.get('count') or 0
        try:
            mod._release_compression_admission()
            return str(mod._compress_admitted_count)
        finally:
            mod._compress_admitted_count = _oc

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

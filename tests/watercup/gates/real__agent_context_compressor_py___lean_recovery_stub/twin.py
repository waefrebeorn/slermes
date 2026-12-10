'''twin for batch166:_lean_recovery_stub.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/context_compressor_tail.py'
    PY_FN = '_lean_recovery_stub'
    C_FN = 'cc166_lean_stub_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        return mod._lean_recovery_stub(fx.get('tool_name'), fx.get('content_len'), fx.get('session_id'))

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

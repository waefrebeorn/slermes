'''twin for batch161:_stall_source_fingerprint.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/conversation_compression.py'
    PY_FN = '_stall_source_fingerprint'
    C_FN = 'cc161_stall_fingerprint_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types
        _agent = _types.SimpleNamespace(
            context_compressor=_types.SimpleNamespace(summary_model=fx.get('summary_model')),
            model=fx.get('agent_model'))
        return mod._stall_source_fingerprint(_agent, fx.get('messages'), fx.get('approx_tokens'))

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

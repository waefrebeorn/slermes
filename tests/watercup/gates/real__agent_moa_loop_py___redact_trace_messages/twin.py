'''twin for batch118:_redact_trace_messages.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/moa_loop.py'
    PY_FN = '_redact_trace_messages'
    C_FN = 'cc118_redact_trace_messages_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        import json as _j
        _o1 = mod._redact_message_content
        mod._redact_message_content = lambda c: f'R<{c}>' if isinstance(c, str) else c
        try:
            return _j.dumps(mod._redact_trace_messages(_copy.deepcopy(fx.get('messages'))), sort_keys=True)
        finally:
            mod._redact_message_content = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

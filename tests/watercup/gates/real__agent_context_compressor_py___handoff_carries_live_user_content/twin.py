'''twin for batch166:_handoff_carries_live_user_content.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/context_compressor_handoff_drive.py'
    PY_FN = '_handoff_carries_live_user_content'
    C_FN = 'cc166_handoff_carries_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        from agent.context_compressor import ContextCompressor as _CC
        _o1 = _CC._strip_context_summary_handoff_message
        _val = None if fx.get('strip_none') else {'role': 'user', 'content': 'ask'}
        _CC._strip_context_summary_handoff_message = staticmethod(lambda message: _val)
        try:
            _msg = {'role': 'user'} if fx.get('is_dict') else 'notadict'
            return str(mod._handoff_carries_live_user_content(_msg))
        finally:
            _CC._strip_context_summary_handoff_message = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

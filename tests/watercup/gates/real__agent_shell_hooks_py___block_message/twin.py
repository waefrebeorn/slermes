'''twin for batch209:_block_message.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/shell_hooks.py'
    PY_FN = '_block_message'
    C_FN = 'cc209_block_message_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        _o1 = mod._DEFAULT_BLOCK_MESSAGE
        mod._DEFAULT_BLOCK_MESSAGE = fx.get('default_msg') or ''
        try:
            return mod._block_message(_copy.deepcopy(fx.get('primary')), _copy.deepcopy(fx.get('secondary')))
        finally:
            mod._DEFAULT_BLOCK_MESSAGE = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

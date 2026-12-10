'''twin for batch110:_shell_head_word.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/display.py'
    PY_FN = '_shell_head_word'
    C_FN = 'cc110_shell_head_word_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        return self._mod._shell_head_word(fx.get('segment') or '')

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

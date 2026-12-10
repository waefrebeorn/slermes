'''twin for batch110:_read_file_line_label.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/display.py'
    PY_FN = '_read_file_line_label'
    C_FN = 'cc110_read_file_line_label_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        import copy as _copy
        return self._mod._read_file_line_label(_copy.deepcopy(fx.get('args') or {}))

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

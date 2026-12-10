'''twin for batch144:_rewrite_system_content_blocks.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/conversation_loop.py'
    PY_FN = '_rewrite_system_content_blocks'
    C_FN = 'cc144_rewrite_system_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        import json as _j
        _sm = _copy.deepcopy(fx.get('system_message'))
        _r = mod._rewrite_system_content_blocks(_sm, fx.get('effective') or '')
        return f"{_r}|{_j.dumps(_sm, sort_keys=True)}"

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

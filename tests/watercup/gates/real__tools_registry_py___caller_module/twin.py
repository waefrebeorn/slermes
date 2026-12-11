'''twin for batch416:_caller_module.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'tools/registry.py'
    PY_FN = '_caller_module'
    C_FN = 'cc416_caller_module_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _ns = {'__name__': fx.get('frame_module') or '', 'mod': mod}
        exec("def _mid():\n    return mod.ToolRegistry._caller_module()\ndef _call():\n    return _mid()", _ns)
        return _ns['_call']()

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

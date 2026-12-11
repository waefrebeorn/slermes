'''twin for batch401:_looks_like_gateway_process.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/status.py'
    PY_FN = '_looks_like_gateway_process'
    C_FN = 'cc401_looks_process_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _o1 = getattr(mod, '_read_process_cmdline', None)
        _o2 = getattr(mod, 'looks_like_gateway_command_line', None)
        if _o1 is not None:
            mod._read_process_cmdline = lambda pid: fx.get('cmdline') or ''
        if _o2 is not None:
            mod.looks_like_gateway_command_line = lambda cmd: bool(fx.get('looks'))
        try:
            return str(mod._looks_like_gateway_process(1234))
        finally:
            if _o1 is not None:
                mod._read_process_cmdline = _o1
            if _o2 is not None:
                mod.looks_like_gateway_command_line = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

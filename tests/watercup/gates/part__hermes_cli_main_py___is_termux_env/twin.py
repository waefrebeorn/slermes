'''twin for batch244:_is_termux_env.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/main_install_repair.py'
    PY_FN = '_is_termux_env'
    C_FN = 'cc244_is_termux_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        return str(mod._is_termux_env(_copy.deepcopy(fx.get('env')) if fx.get('env') is not None else {}))

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

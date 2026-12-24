"""twin for hermes_cli/proxy_cli.py:_yn — value comparison."""
import json as _j
from watercup_twin_runtime import TwinBase
class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/proxy_cli.py"
    PY_FN = "_yn"
    C_FN = "cc1766_yn_json"
    def call(self, inp, inputs, idx=0):
        fx = _j.loads(bytes.fromhex(_j.loads(inp)["fx_hex"]).decode("utf-8"))
        return self._fn(fx.get("value"))
    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))
_t = _Twin()
trace = _t.trace
run = _t.run

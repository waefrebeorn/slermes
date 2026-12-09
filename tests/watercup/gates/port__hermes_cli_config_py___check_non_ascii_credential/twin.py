'''twin for hermes_cli/config.py:_check_non_ascii_credential.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/config.py"
    PY_FN = "_check_non_ascii_credential"
    C_FN = "cfg25_check_non_ascii_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import io as _io, contextlib as _ctx
        mod = _sys.modules.get("hermes_cli.config")
        _buf = _io.StringIO()
        with _ctx.redirect_stderr(_buf):
            _r = mod._check_non_ascii_credential(fx.get("key") or "", fx.get("value") or "")
        return _r + "|" + _buf.getvalue()

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run

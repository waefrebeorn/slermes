'''twin for hermes_cli/session_export_html.py:_escape_html.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/session_export_html.py"
    PY_FN = "_escape_html"
    C_FN = "seh_escape_html_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.session_export_html")
        return mod._escape_html(bytes.fromhex(fx["text_hex"]).decode("utf-8") if "text_hex" in fx else fx.get("text"))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run

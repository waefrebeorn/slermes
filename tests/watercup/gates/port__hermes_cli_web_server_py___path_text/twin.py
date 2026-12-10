'''twin for hermes_cli/web_server.py:_path_text.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/web_server.py"
    PY_FN = "_path_text"
    C_FN = "wsf39_path_text_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import hermes_cli.web_server_files as _f
        try:
            return _f._path_text(fx.get("raw_path"))
        except Exception as e:
            return "exc:%s:%s:%s" % (type(e).__name__, getattr(e, "status_code", ""), getattr(e, "detail", e))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run

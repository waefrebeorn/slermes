'''twin for hermes_cli/web_server.py:_safe_backup_upload_name.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/web_server.py"
    PY_FN = "_safe_backup_upload_name"
    C_FN = "ws40_safe_backup_upload_name_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import hermes_cli.web_routers.ops as _ops
        return _ops._safe_backup_upload_name(fx.get("filename"))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run

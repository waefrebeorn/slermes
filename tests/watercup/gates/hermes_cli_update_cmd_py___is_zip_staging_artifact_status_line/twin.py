'''twin for hermes_cli/update_cmd.py:_is_zip_staging_artifact_status_line.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/update_cmd.py"
    PY_FN = "_is_zip_staging_artifact_status_line"
    C_FN = "uc_is_zip_staging_line_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.update_cmd")
        return "true" if mod._is_zip_staging_artifact_status_line(fx.get("line") or "", fx.get("staged") or ()) else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run

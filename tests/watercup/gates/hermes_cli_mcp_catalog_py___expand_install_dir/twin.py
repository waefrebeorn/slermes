'''twin for hermes_cli/mcp_catalog.py:_expand_install_dir.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/mcp_catalog.py"
    PY_FN = "_expand_install_dir"
    C_FN = "mc_expand_install_dir_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.mcp_catalog")
        from pathlib import Path as _P
        try:
            d = fx.get("install_dir")
            return mod._expand_install_dir(fx.get("value") or "", d if d else None)
        except Exception as e:
            return "exc:%s" % e

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run

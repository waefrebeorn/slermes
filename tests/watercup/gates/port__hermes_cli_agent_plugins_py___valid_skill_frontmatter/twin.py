'''twin for hermes_cli/agent_plugins.py:_valid_skill_frontmatter.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/agent_plugins.py"
    PY_FN = "_valid_skill_frontmatter"
    C_FN = "ap_valid_skill_frontmatter_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.agent_plugins")
        r = mod._valid_skill_frontmatter(fx.get("frontmatter") or {}, fx.get("directory_name") or "")
        return "null" if r is None else r

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run

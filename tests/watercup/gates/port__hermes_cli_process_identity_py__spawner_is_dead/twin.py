'''twin for hermes_cli/process_identity.py:spawner_is_dead.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/process_identity.py"
    PY_FN = "spawner_is_dead"
    C_FN = "pid35_spawner_is_dead_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.process_identity")
        _o1 = getattr(mod, "_entry_boot", None)
        _o2 = getattr(mod, "_pid_alive_matches", None)
        if _o1 is not None: mod._entry_boot = lambda e, k: fx.get("boot")
        if _o2 is not None: mod._pid_alive_matches = lambda pid, create, boot = None: fx.get("alive")
        try:
            r = mod.spawner_is_dead(fx.get("entry") or {})
            return "null" if r is None else ("true" if r else "false")
        finally:
            if _o1 is not None: mod._entry_boot = _o1
            if _o2 is not None: mod._pid_alive_matches = _o2

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run

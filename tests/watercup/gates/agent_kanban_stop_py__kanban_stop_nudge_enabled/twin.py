"""twin for agent/kanban_stop.py:kanban_stop_nudge_enabled (env + dispatcher seams)."""
import os as _os
_os.environ.setdefault("USERPROFILE", "C:/Users/eman5")
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/kanban_stop.py"
    PY_FN = "kanban_stop_nudge_enabled"
    C_FN = "ks_nudge_enabled_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.kanban_stop")
        saved = {k: _os.environ.get(k) for k in ("HERMES_KANBAN_TASK", "HERMES_KANBAN_STOP_NUDGE")}
        for k, v in (("HERMES_KANBAN_TASK", fx.get("task")), ("HERMES_KANBAN_STOP_NUDGE", fx.get("nudge_env"))):
            if v is None:
                _os.environ.pop(k, None)
            else:
                _os.environ[k] = v
        disp_mod = _sys.modules.get("agent.delegation_context")
        old = getattr(disp_mod, "is_dispatcher_owned_worker_context", None)
        if disp_mod is not None:
            disp_mod.is_dispatcher_owned_worker_context = lambda: bool(fx.get("dispatcher", True))
        try:
            # owned_kanban_task resolves the name in kanban_stop globals if imported there
            if "is_dispatcher_owned_worker_context" in mod.__dict__:
                saved_fn = mod.__dict__["is_dispatcher_owned_worker_context"]
                mod.__dict__["is_dispatcher_owned_worker_context"] = lambda: bool(fx.get("dispatcher", True))
            else:
                saved_fn = None
            try:
                return "true" if mod.kanban_stop_nudge_enabled() else "false"
            finally:
                if saved_fn is not None:
                    mod.__dict__["is_dispatcher_owned_worker_context"] = saved_fn
        finally:
            if disp_mod is not None and old is not None:
                disp_mod.is_dispatcher_owned_worker_context = old
            for k, v in saved.items():
                if v is None:
                    _os.environ.pop(k, None)
                else:
                    _os.environ[k] = v

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run

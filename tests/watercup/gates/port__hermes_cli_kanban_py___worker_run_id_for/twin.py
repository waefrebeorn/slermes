'''twin for hermes_cli/kanban.py:_worker_run_id_for.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/kanban.py"
    PY_FN = "_worker_run_id_for"
    C_FN = "kc31_worker_run_id_for_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import os as _os
        mod = _sys.modules.get("hermes_cli.kanban")
        _o1 = _os.environ.get("HERMES_KANBAN_TASK")
        _o2 = _os.environ.get("HERMES_KANBAN_RUN_ID")
        if fx.get("env_task") is None:
            _os.environ.pop("HERMES_KANBAN_TASK", None)
        else:
            _os.environ["HERMES_KANBAN_TASK"] = fx.get("env_task")
        if fx.get("env_run") is None:
            _os.environ.pop("HERMES_KANBAN_RUN_ID", None)
        else:
            _os.environ["HERMES_KANBAN_RUN_ID"] = fx.get("env_run")
        try:
            r = mod._worker_run_id_for(fx.get("task_id") or "")
            return "null" if r is None else str(r)
        except Exception as e:
            return "exc:%s:%s" % (type(e).__name__, e)
        finally:
            for _k, _o in (("HERMES_KANBAN_TASK", _o1), ("HERMES_KANBAN_RUN_ID", _o2)):
                if _o is None:
                    _os.environ.pop(_k, None)
                else:
                    _os.environ[_k] = _o

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run

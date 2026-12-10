'''twin for hermes_cli/kanban_db.py:task_attachments_dir.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/kanban_db.py"
    PY_FN = "task_attachments_dir"
    C_FN = "kb31_task_attachments_dir_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        from pathlib import Path as _P
        import os as _os
        mod = _sys.modules.get("hermes_cli.kanban_db")
        _orig_pin = _os.environ.get("HERMES_KANBAN_WORKSPACES_ROOT")
        _orig_pin2 = _os.environ.get("HERMES_KANBAN_ATTACHMENTS_ROOT")
        _os.environ["HERMES_KANBAN_WORKSPACES_ROOT"] = fx.get("pin") or ""
        _os.environ["HERMES_KANBAN_ATTACHMENTS_ROOT"] = fx.get("pin") or ""
        _orig_home = getattr(mod, "kanban_home", None)
        if _orig_home is not None:
            mod.kanban_home = lambda: _P(fx.get("home") or "")
        _orig_cur = getattr(mod, "get_current_board", None)
        if _orig_cur is not None:
            mod.get_current_board = lambda: fx.get("current_board") or "default"
        _orig_intent = getattr(mod, "_explicit_board_intent_pinned", None)
        if _orig_intent is not None:
            mod._explicit_board_intent_pinned = lambda: bool(fx.get("pinned_intent"))
        try:
            _tok = mod._CURRENT_BOARD_OVERRIDE.set(fx.get("scoped") or "")
        except Exception:
            _tok = None
        _orig_eu = _os.path.expanduser
        def _eu(p):
            if isinstance(p, str) and p.startswith("~"):
                return (fx.get("home") or "") + p[1:]
            return p
        _os.path.expanduser = _eu
        try:
            return str(mod.task_attachments_dir(fx.get("task_id") or "", board=fx.get("board")))
        finally:
            _os.path.expanduser = _orig_eu
            try:
                if _tok is not None:
                    mod._CURRENT_BOARD_OVERRIDE.reset(_tok)
            except Exception:
                pass
            if _orig_intent is not None:
                mod._explicit_board_intent_pinned = _orig_intent
            if _orig_cur is not None:
                mod.get_current_board = _orig_cur
            if _orig_home is not None:
                mod.kanban_home = _orig_home
            for _k, _o in (("HERMES_KANBAN_WORKSPACES_ROOT", _orig_pin), ("HERMES_KANBAN_ATTACHMENTS_ROOT", _orig_pin2)):
                if _o is None:
                    _os.environ.pop(_k, None)
                else:
                    _os.environ[_k] = _o

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run

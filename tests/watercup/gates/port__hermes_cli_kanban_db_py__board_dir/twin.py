'''twin for hermes_cli/kanban_db.py:board_dir.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/kanban_db.py"
    PY_FN = "board_dir"
    C_FN = "kb30_board_dir_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        from pathlib import Path as _P
        mod = _sys.modules.get("hermes_cli.kanban_db")
        _orig_home = getattr(mod, "kanban_home", None)
        if _orig_home is not None:
            mod.kanban_home = lambda: _P(fx.get("home") or "")
        try:
            return str(mod.board_dir(fx.get("board")))
        except Exception as e:
            return "exc:%s:%s" % (type(e).__name__, e)
        finally:
            if _orig_home is not None:
                mod.kanban_home = _orig_home

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run

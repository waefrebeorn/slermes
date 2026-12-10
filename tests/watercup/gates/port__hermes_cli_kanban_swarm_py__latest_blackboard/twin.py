'''twin for hermes_cli/kanban_swarm.py:latest_blackboard.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/kanban_swarm.py"
    PY_FN = "latest_blackboard"
    C_FN = "ksw31_latest_blackboard_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(bytes.fromhex(_json.loads(inp)["fx_hex"]).decode("utf-8")) if "fx_hex" in inp else _json.loads(inp)
        import sqlite3 as _sq, tempfile as _tf, os as _os, types as _types
        mod = _sys.modules.get("hermes_cli.kanban_swarm")
        _orig = getattr(mod.kb, "list_comments", None)
        _comments = [_types.SimpleNamespace(body=c.get("body"), author=c.get("author")) for c in (fx.get("comments") or [])]
        mod.kb.list_comments = lambda conn, tid: _comments
        try:
            return _json.dumps(mod.latest_blackboard(None, fx.get("root_id") or "t_root"))
        finally:
            if _orig is not None:
                mod.kb.list_comments = _orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run

"""twin for agent/markdown_tables.py:split_table_row -- rewired 2026-12-13; the harness was a gap sentinel."""
import json as _json

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/markdown_tables.py"
    PY_FN = "split_table_row"
    C_FN = "mdt_split_table_row"

    def norm(self, c, result):
        c.valstr(_json.dumps(list(result or []), separators=(",", ":")) if result is not None else "[]")


_t = _Twin()
trace = _t.trace
run = _t.run

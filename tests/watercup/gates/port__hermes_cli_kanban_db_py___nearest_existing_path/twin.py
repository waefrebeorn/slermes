"""twin for hermes_cli/kanban_db_workspace.py:_nearest_existing_path -- rewired 2026-12-13; the harness was a gap sentinel."""
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/kanban_db_workspace.py"
    PY_FN = "_nearest_existing_path"
    C_FN = "kdb_nearest_existing_path"

    def call(self, inp, inputs, idx=0):
        # The reference takes a Path, not a str: passing the fixture through unchanged raised
        # AttributeError on .exists() for every input, so the twin answered one error cup and the gate
        # could not measure anything.
        raw = inp
        if isinstance(raw, str):
            try:
                import json as _j
                raw = _j.loads(raw)
            except Exception:
                pass
        if raw is None:
            raw = "."
        return self._fn(Path(str(raw)))

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

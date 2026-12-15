"""twin for hermes_cli/loops.py:parse_loop_args (thin: shared runtime, cross-OS)."""
import json as _json
import inspect as _ic

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/loops.py"
    PY_FN = "parse_loop_args"
    C_FN = "loops_parse_loop_args"

    def norm(self, c, result):
        if _ic.iscoroutine(result):
            import asyncio as _aio
            result = _aio.run(result)
        if isinstance(result, (dict, list)):
            c.valstr(_json.dumps(result, separators=(",", ":")))
        else:
            c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
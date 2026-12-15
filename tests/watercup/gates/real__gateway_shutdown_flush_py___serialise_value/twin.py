"""twin for gateway/shutdown_flush.py:_serialise_value -- rewired 2026-12-13; the harness was a gap sentinel."""
import json as _json

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/shutdown_flush.py"
    PY_FN = "_serialise_value"
    C_FN = "shutdown_flush_serialise_value"

    def norm(self, c, result):
        # the C returns json_serialize() output (compact); str(dict) is a Python repr with single quotes
        c.valstr(_json.dumps(result, ensure_ascii=False, separators=(",", ":"), default=str) if result is not None else "null")


_t = _Twin()
trace = _t.trace
run = _t.run

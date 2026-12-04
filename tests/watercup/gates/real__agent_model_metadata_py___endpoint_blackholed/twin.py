"""twin for agent/model_metadata.py:_endpoint_blackholed.

Python is driven by time.monotonic() and a module constant, so the twin replaces this module's
`time` binding with a fake clock and rebinds the TTL constant. Both sides are asked the identical
question: note these endpoints, advance to `now`, is `check` blackholed, and how many entries are
left (len proves the expiry DELETES).
"""
import json
import types

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/model_metadata.py"
    PY_FN = "_endpoint_blackholed"
    C_FN = "mm_endpoint_blackholed"

    def call(self, inp, inputs, idx=0):
        spec = json.loads(inp)
        base_ns = 5e11
        clock = {"now": base_ns / 1e9}
        fake = types.SimpleNamespace(monotonic=lambda: clock["now"])
        orig_time = self._mod.time
        orig_ttl = self._mod._ENDPOINT_BLACKHOLE_TTL_SECONDS
        try:
            self._mod.time = fake
            self._mod._ENDPOINT_BLACKHOLE_TTL_SECONDS = float(spec.get("ttl", 30))
            self._mod._endpoint_blackhole_cache.clear()
            for n in spec.get("notes") or []:
                clock["now"] = base_ns / 1e9 - float(n.get("age", 0))
                self._mod._note_endpoint_blackholed(n.get("url", ""))
            clock["now"] = base_ns / 1e9 + float(spec.get("now", 0))
            r = self._mod._endpoint_blackholed(spec.get("check", ""))
            return f"{1 if r else 0};len={len(self._mod._endpoint_blackhole_cache)}"
        finally:
            self._mod.time = orig_time
            self._mod._ENDPOINT_BLACKHOLE_TTL_SECONDS = orig_ttl
            self._mod._endpoint_blackhole_cache.clear()

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run

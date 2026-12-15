"""twin for agent/memory_context.py::StreamingContextScrubber.feed.

The old twin pointed at agent/memory_manager.py::feed -- a function that does not exist there (the
module only has scrub()) -- so every Python cup was the same ERROR and nothing was measured.
Each fixture gets a FRESH scrubber (reset state), matching the C mgr_scrubber_feed(text).
"""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/memory_context.py"
    PY_FN = "feed"
    C_FN = "mgr_scrubber_feed"

    def call(self, inp, inputs, idx=0):
        from agent.memory_context import StreamingContextScrubber
        text = "" if inp is None else str(inp)
        return StreamingContextScrubber().feed(text)

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

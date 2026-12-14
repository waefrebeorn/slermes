"""twin for gateway/hosted_room_discussion.py:_unaddressed_member_mentions -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/hosted_room_discussion.py"
    PY_FN = "_unaddressed_member_mentions"
    C_FN = "unaddressed_member_mentions"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

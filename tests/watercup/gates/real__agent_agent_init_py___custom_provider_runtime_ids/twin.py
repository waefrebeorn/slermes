"""twin for agent/agent_init.py::_custom_provider_runtime_ids.

Returns a Python SET. str(set) is not a stable rendering: the iteration order of a set of strings depends
on hash randomisation, so the cup differed run to run (and never matched the C's JSON array). Both sides now
render the identities as a compact, SORTED JSON array -- the deterministic form of the same set.
"""
import json as _json

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/agent_init.py"
    PY_FN = "_custom_provider_runtime_ids"
    C_FN = "agent_agent_init_u_custom_provider_runtime_ids"

    def norm(self, c, result):
        if result is None:
            c.valstr("[]")
        elif isinstance(result, (list, tuple, set, frozenset)):
            c.valstr(_json.dumps(sorted(str(x) for x in result), separators=(",", ":"), ensure_ascii=False))
        else:
            c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

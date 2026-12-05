"""twin for agent/auxiliary_client.py:_to_openai_base_url (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "agent/auxiliary_openai_url.py"
    PY_FN = "_to_openai_base_url"
    C_FN = "_to_openai_base_url"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

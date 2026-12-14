"""twin for agent/model_metadata.py:_codex_oauth_token_fingerprint -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/model_metadata.py"
    PY_FN = "_codex_oauth_token_fingerprint"
    C_FN = "agent_model_metadata_u_codex_oauth_token_fingerprint"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

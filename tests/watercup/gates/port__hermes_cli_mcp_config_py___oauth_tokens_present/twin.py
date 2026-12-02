"""twin for hermes_cli/mcp_config.py:_oauth_tokens_present."""
import os
from watercup_twin_runtime import TwinBase


def _mk_token(name):
    """The fixture: a token file exists for names starting with "present".

    Mirrors harness.c's mk_token() exactly, against the sandbox home the runner
    exports to both sides (SLERMES_HOME / HERMES_HOME)."""
    if not str(name).startswith("present"):
        return
    home = os.environ.get("SLERMES_HOME") or os.environ.get("HERMES_HOME")
    if not home:
        return
    safe = "".join(c if (c.isalnum() or c in "_-") else "_" for c in str(name))
    safe = safe.strip("_")[:128] or "default"
    d = os.path.join(home, "mcp-tokens")
    os.makedirs(d, exist_ok=True)
    with open(os.path.join(d, safe + ".json"), "w", encoding="utf-8") as fh:
        fh.write("{}")


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/mcp_config.py"
    PY_FN = "_oauth_tokens_present"
    C_FN = "hermes_cli_mcp_config_u_oauth_tokens_present"

    def call(self, inp, inputs, idx=0):
        _mk_token(inp)
        return self._fn(inp)

    def norm(self, c, result):
        c.valstr("1" if result else "0")


_t = _Twin()
trace = _t.trace
run = _t.run

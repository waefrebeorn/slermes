"""twin for agent/acp_client.py:_render_message_content -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/acp_client.py"
    PY_FN = "_render_message_content"
    C_FN = "cac_render_message_content"

    def call(self, inp, inputs, idx=0):
        # The fixture is a JSON value when it parses ("[1,2]", {"text": ...}) and a bare string when it
        # does not ("  padded"). Passing it through unchanged made Python see the TEXT "[1,2]" and answer
        # "[1,2]" where the port answers "" for a list with no text parts.
        raw = inp
        if isinstance(raw, str):
            try:
                import json as _j
                raw = _j.loads(raw)
            except Exception:
                raw = inp
        return self._fn(raw)

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

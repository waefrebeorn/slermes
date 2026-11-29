"""twin for gateway/platforms/api_server.py:_content_has_visible_payload.

Takes Any: a str, or a list of parts. The harness hands the C a serialised string, so this twin decodes JSON first
and passes the resulting object when the text is a JSON container -- otherwise the Python side would see the raw
bytes of a JSON array as a str, take the text branch, and disagree with a correct port for every list fixture.
"""
import json

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/platforms/api_server.py"
    PY_FN = "_content_has_visible_payload"
    C_FN = "apicp_content_has_visible_payload"

    def call(self, inp, inputs, idx=0):
        value = inp
        probe = inp.strip() if isinstance(inp, str) else ""
        if probe[:1] in ("[", "{"):
            try:
                value = json.loads(inp)
            except Exception:
                value = inp
        return self._fn(value)

    def norm(self, c, result):
        c.valstr("1" if result else "0")


_t = _Twin()
trace = _t.trace
run = _t.run

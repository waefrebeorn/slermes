"""twin for agent/secret_sources/bitwarden.py::_token_fingerprint (== _cache.fingerprint, 16 hex).

WAS: PY_MODULE hermes_cli/auth_nous.py, whose _token_fingerprint is a DIFFERENT function (12 hex, None for
blank). A 2026-12-13 re-point moved the gate there because the name matched; the C port (bw_fingerprint_json,
16 hex of the material, never None) is bitwarden's alias of agent/secret_sources/_cache.py::fingerprint.
"""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/secret_sources/bitwarden.py"
    PY_FN = "_token_fingerprint"
    C_FN = "bw_fingerprint_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(inp)
        return self._mod._token_fingerprint(fx.get("material") or "")

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

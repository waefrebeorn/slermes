'''twin for hermes_cli/dashboard_auth/cookies.py:read_sso_attempt_cookie.'''
import types as _types

from watercup_twin_runtime import TwinBase


def _req(fx):
    return _types.SimpleNamespace(
        cookies=fx.get('cookies') or {},
        url=_types.SimpleNamespace(scheme=fx.get('scheme') or ''),
        headers={'x-forwarded-prefix': fx.get('prefix_header') or ''},
    )


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/dashboard_auth/cookies.py"
    PY_FN = "read_sso_attempt_cookie"
    C_FN = "dac_read_sso_attempt_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get('hermes_cli.dashboard_auth.cookies')
        r = mod.read_sso_attempt_cookie(_req(fx), fx.get("gateway") or "")
        return "null" if r is None else r

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run

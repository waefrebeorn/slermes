'''twin for hermes_cli/dashboard_auth/cookies.py:set_session_provider_cookie (fake response).'''
from watercup_twin_runtime import TwinBase


class _FakeResp:
    def __init__(self):
        self.calls = []

    def set_cookie(self, key, value, **kwargs):
        self.calls.append((key, value, kwargs))


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/dashboard_auth/cookies.py"
    PY_FN = "set_session_provider_cookie"
    C_FN = "dac_set_session_provider_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.dashboard_auth.cookies")
        resp = _FakeResp()
        mod.set_session_provider_cookie(
            resp, provider=fx.get("provider") or "",
            use_https=bool(fx.get("use_https")), prefix=fx.get("prefix") or "",
            gateway=fx.get("gateway") or "")
        if not resp.calls:
            return "null"
        key, value, kwargs = resp.calls[0]
        attrs = ",".join("%s=%s" % (k, v) for k, v in kwargs.items())
        return "%s=%s|%s|%s" % (key, value, kwargs.get("max_age"), attrs)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run

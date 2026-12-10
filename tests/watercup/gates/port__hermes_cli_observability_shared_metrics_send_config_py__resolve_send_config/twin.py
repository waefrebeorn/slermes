'''twin for hermes_cli/observability/shared_metrics_send_config.py:resolve_send_config.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/observability/shared_metrics_send_config.py"
    PY_FN = "resolve_send_config"
    C_FN = "sc35_resolve_send_config_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.observability.shared_metrics_send_config")
        _orig = getattr(mod, "_LOCAL_HOSTS", None)
        if _orig is not None:
            mod._LOCAL_HOSTS = frozenset(fx.get("local_hosts") or [])
        try:
            r = mod.resolve_send_config(fx.get("config"))
            return "%s|%s|%s" % (str(r.enabled).lower(), str(r.send).lower(), r.endpoint)
        finally:
            if _orig is not None:
                mod._LOCAL_HOSTS = _orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run

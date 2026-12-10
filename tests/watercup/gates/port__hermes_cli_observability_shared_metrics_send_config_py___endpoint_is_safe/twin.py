'''twin for hermes_cli/observability/shared_metrics_send_config.py:_endpoint_is_safe.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/observability/shared_metrics_send_config.py"
    PY_FN = "_endpoint_is_safe"
    C_FN = "sc35_endpoint_is_safe_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.observability.shared_metrics_send_config")
        _orig = getattr(mod, "_LOCAL_HOSTS", None)
        if _orig is not None:
            mod._LOCAL_HOSTS = frozenset(fx.get("local_hosts") or [])
        try:
            return "true" if mod._endpoint_is_safe(fx.get("endpoint") or "") else "false"
        finally:
            if _orig is not None:
                mod._LOCAL_HOSTS = _orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run

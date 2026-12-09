"""twin for agent/bedrock_adapter.py:is_stale_connection_error.
botocore/urllib3 are not installed in the gate venv, so the stale type
set is fabricated (same class names/modules) and _stale_error_types is
patched to return it -- the fn logic under test is the live one."""
from watercup_twin_runtime import TwinBase


def _exc_classes():
    out = {}
    for modname, names in (
        ("botocore.exceptions", ("ConnectionError", "HTTPClientError")),
        ("urllib3.exceptions", ("ProtocolError", "NewConnectionError", "ConnectionError")),
    ):
        for n in names:
            out["%s.%s" % (modname, n)] = type(n, (Exception,), {"__module__": modname})
    return out


class _Twin(TwinBase):
    PY_MODULE = "agent/bedrock_adapter.py"
    PY_FN = "is_stale_connection_error"
    C_FN = "bedrock_is_stale_connection_error"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.bedrock_adapter")
        classes = _exc_classes()
        mod._stale_error_types = lambda: tuple(classes.values())
        if fx.get("is_assertion"):
            modname = (fx.get("frames") or ["myapp.x"])[0]
            ns = {"__name__": modname}
            exec("def _raise():\n    raise AssertionError('boom')\n", ns)
            try:
                ns["_raise"]()
                exc = None
            except AssertionError as e:
                exc = e
        else:
            cls = classes.get(fx.get("type") or "")
            exc = cls("x") if cls is not None else ValueError("x")
        return "true" if mod.is_stale_connection_error(exc) else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run

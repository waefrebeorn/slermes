"""twin for agent/error_classifier.py:_extract_status_code."""
from watercup_twin_runtime import TwinBase


def _exc(mod, fx):
    e = _ns()
    return e


def _ns():
    import types as _t
    return _t.SimpleNamespace()


def _build(fx):
    e = _ns()
    if "status_code" in fx:
        e.status_code = fx["status_code"]
    if "status" in fx:
        e.status = fx["status"]
    if "body" in fx:
        e.body = fx["body"]
    resp = fx.get("response")
    if isinstance(resp, dict):
        if "ResponseMetadata" in resp:
            e.response = resp
        else:
            r = _ns()
            if "status_code" in resp:
                r.status_code = resp["status_code"]
            r._json = resp.get("__json__")
            r.json = lambda _r=r: _r._json
            e.response = r
    if "cause" in fx:
        e.__cause__ = _build(fx["cause"])
    if "context" in fx:
        e.__context__ = _build(fx["context"])
    return e


class _Twin(TwinBase):
    PY_MODULE = "agent/error_classifier.py"
    PY_FN = "_extract_status_code"
    C_FN = "ec_extract_status_code"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.error_classifier")
        r = mod._extract_status_code(_build(fx))
        return str(r) if r is not None else "0"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run

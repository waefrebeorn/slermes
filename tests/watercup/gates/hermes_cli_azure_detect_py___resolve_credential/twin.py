'''twin for hermes_cli/azure_detect.py:_resolve_credential (fake callables).'''
from watercup_twin_runtime import TwinBase


def _provider(spec):
    if spec is None:
        return None
    kind = spec.get("kind")
    if kind == "callable":
        return lambda: spec.get("value")
    if kind == "callable_raises":
        def _raise():
            raise RuntimeError("mint failed")
        return _raise
    if kind == "str":
        return spec.get("value")
    return spec.get("value")


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/azure_detect.py"
    PY_FN = "_resolve_credential"
    C_FN = "azd_resolve_credential_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.azure_detect")
        token, mode = mod._resolve_credential(
            _provider(fx.get("api_key")),
            token_provider=_provider(fx.get("token_provider")),
        )
        return "%s|%s" % (token if token else "null", mode)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run

'''twin for hermes_cli/suggestions_cmd.py:_resolve_origin.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/suggestions_cmd.py"
    PY_FN = "_resolve_origin"
    C_FN = "sgc_resolve_origin_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.suggestions_cmd")
        import cron.job_args as _ja
        orig = getattr(_ja, "_origin_from_env", None)
        def _fake():
            if fx.get("raises"):
                raise RuntimeError("boom")
            return fx.get("origin")
        if orig is not None:
            _ja._origin_from_env = _fake
        try:
            r = mod._resolve_origin()
            return "null" if r is None else _json.dumps(r)
        finally:
            if orig is not None:
                _ja._origin_from_env = orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run

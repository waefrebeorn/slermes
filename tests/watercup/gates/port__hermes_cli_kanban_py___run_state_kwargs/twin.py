'''twin for hermes_cli/kanban.py:_run_state_kwargs.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/kanban.py"
    PY_FN = "_run_state_kwargs"
    C_FN = "kc31_run_state_kwargs_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import types as _types, io as _io, contextlib as _ctx
        mod = _sys.modules.get("hermes_cli.kanban")
        _args = _types.SimpleNamespace(state_type=fx.get("state_type"), state_name=fx.get("state_name"))
        _buf = _io.StringIO()
        with _ctx.redirect_stderr(_buf):
            _kw, _rc = mod._run_state_kwargs(_args, fx.get("cmd") or "")
        _err = _buf.getvalue().rstrip(chr(10))
        return "%s|%d|%s" % ("null" if _kw is None else _json.dumps(_kw), _rc, _err)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run

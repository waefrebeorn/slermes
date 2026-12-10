'''twin for hermes_cli/update_cmd.py:_format_time_ago.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/update_cmd.py"
    PY_FN = "_format_time_ago"
    C_FN = "uc37_format_time_ago_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import datetime as _dtmod
        mod = _sys.modules.get("hermes_cli.update_cmd")
        _orig_cls = _dtmod.datetime
        class _Fake(_orig_cls):
            @classmethod
            def now(cls, tz = None):
                return _orig_cls.fromtimestamp(fx.get("now") or 0.0, tz=_dtmod.timezone.utc)
        _dtmod.datetime = _Fake
        try:
            return mod._format_time_ago(fx.get("iso_ts") or "")
        finally:
            _dtmod.datetime = _orig_cls

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run

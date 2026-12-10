'''twin for hermes_cli/main.py:_first_positional_argv.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/main.py"
    PY_FN = "_first_positional_argv"
    C_FN = "kc32_first_positional_argv_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import hermes_cli._parser as _parser
        mod = _sys.modules.get("hermes_cli.main")
        _orig_argv = list(_sys.argv)
        _orig_sets = getattr(_parser, "top_level_value_flag_sets", None)
        _orig_pre = getattr(_parser, "PRE_ARGPARSE_INHERITED_FLAGS", None)
        if _orig_sets is not None:
            _parser.top_level_value_flag_sets = lambda: (set(fx.get("value_flags") or []), set())
        if _orig_pre is not None:
            _parser.PRE_ARGPARSE_INHERITED_FLAGS = []
        try:
            _sys.argv = ["hermes"] + list(fx.get("argv") or [])
            r = mod._first_positional_argv()
            return "null" if r is None else r
        finally:
            _sys.argv = _orig_argv
            if _orig_sets is not None:
                _parser.top_level_value_flag_sets = _orig_sets
            if _orig_pre is not None:
                _parser.PRE_ARGPARSE_INHERITED_FLAGS = _orig_pre

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run

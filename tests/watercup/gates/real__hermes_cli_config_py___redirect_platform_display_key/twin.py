from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/config.py"
    PY_FN = "_redirect_platform_display_key"
    C_FN = "config_redirect_platform_display_key"

    def call(self, inp, inputs, idx=0):
        key, note = self._fn(inp)
        return "%s|%s" % (key, note or "")

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run

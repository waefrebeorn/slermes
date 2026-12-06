from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/config.py"
    PY_FN = "format_managed_message"
    C_FN = "cfg_format_managed_message"

    def call(self, inp, inputs, idx=0):
        action_s, _, system_s = inp.partition("|")
        kwargs = {}
        if action_s != "-":
            kwargs["action"] = action_s
        if system_s == "-":
            return self._fn(**kwargs)
        saved = self._mod.get_managed_system
        self._mod.get_managed_system = lambda: system_s
        try:
            return self._fn(**kwargs)
        finally:
            self._mod.get_managed_system = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run

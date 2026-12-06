from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/config.py"
    PY_FN = "_env_var_policy_name"
    C_FN = "config_py_env_var_policy_name"

    def call(self, inp, inputs, idx=0):
        key, mode = inp.rsplit("|", 1)
        is_windows = {"win": True, "posix": False}.get(mode)
        return self._fn(key, is_windows=is_windows)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run

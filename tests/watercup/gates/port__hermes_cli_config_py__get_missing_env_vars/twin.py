import json
import os
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/config.py"
    PY_FN = "get_missing_env_vars"
    C_FN = "cfg_get_missing_env_vars_core"

    def call(self, inp, inputs, idx=0):
        req_s, opt_s, only_s = inp.split("|", 2)
        os.environ["WC_SET_VAR"] = "present"
        os.environ.pop("WC_MISSING_VAR", None)
        saved = (self._mod.REQUIRED_ENV_VARS, self._mod.OPTIONAL_ENV_VARS, self._mod.get_env_value)
        self._mod.REQUIRED_ENV_VARS = json.loads(req_s)
        self._mod.OPTIONAL_ENV_VARS = json.loads(opt_s)
        self._mod.get_env_value = lambda k: os.environ.get(k)
        try:
            result = self._fn(required_only=(only_s == "1"))
        finally:
            (self._mod.REQUIRED_ENV_VARS, self._mod.OPTIONAL_ENV_VARS, self._mod.get_env_value) = saved
        return json.dumps(result)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run

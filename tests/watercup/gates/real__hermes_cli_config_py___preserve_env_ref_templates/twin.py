import json
import os
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/config.py"
    PY_FN = "_preserve_env_ref_templates"
    C_FN = "config_py_preserve_env_ref_templates"

    def _parse(self, s):
        return None if s == "-" else json.loads(s)

    def call(self, inp, inputs, idx=0):
        os.environ["WC_TVAR"] = "tval"
        cur_s, raw_s, loaded_s = inp.split("|", 2)
        result = self._fn(self._parse(cur_s), self._parse(raw_s), self._parse(loaded_s))
        return json.dumps(result)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run

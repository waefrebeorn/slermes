"""twin for hermes_cli/config.py:_env_expand_match.

Fixtures are match-group-1 strings; the twin builds a real re.Match
from the module's own _ENV_REF_RE over "${<fixture>}" and calls the
LIVE function. WC_TVAR/WC_EMPTY mirror the harness setenv.
"""
import os
import re

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/config.py"
    PY_FN = "_env_expand_match"
    C_FN = "config_py_env_expand_match"

    def call(self, inp, inputs, idx=0):
        os.environ["WC_TVAR"] = "tval"
        os.environ["WC_EMPTY"] = ""
        m = self._mod._ENV_REF_RE.search("${" + inp + "}")
        return self._mod._env_expand_match(m)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run

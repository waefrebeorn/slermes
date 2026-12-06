"""twin for hermes_cli/config.py:get_env_path.

Env-mode fixtures mirror the harness set_mode exactly; pack the path
with backslashes normalized to '/'.
"""
import os

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/config.py"
    PY_FN = "get_env_path"
    C_FN = "config_get_env_path"

    def call(self, inp, inputs, idx=0):
        mode = inp.strip()
        for k in ("HERMES_HOME", "HERMES_DATA_DIR_SUFFIX", "LOCALAPPDATA"):
            os.environ.pop(k, None)
        os.environ["WC_HOME_VAR"] = "wcv"
        if mode == "rel":
            os.environ["HERMES_HOME"] = "wc_home_rel"
        elif mode == "dot":
            os.environ["HERMES_HOME"] = "."
        elif mode == "dotsub":
            os.environ["HERMES_HOME"] = "./sub"
        elif mode == "var":
            os.environ["HERMES_HOME"] = "$WC_HOME_VAR/sub"
        elif mode == "pct":
            os.environ["HERMES_HOME"] = "%WC_HOME_VAR%/sub"
        elif mode == "tilde":
            os.environ["HERMES_HOME"] = "~/wc_tilde"
        elif mode == "default":
            os.environ["LOCALAPPDATA"] = "wc_localappdata"
        elif mode == "suffix":
            os.environ["LOCALAPPDATA"] = "wc_localappdata"
            os.environ["HERMES_DATA_DIR_SUFFIX"] = "_test"
        elif mode == "blank":
            os.environ["HERMES_HOME"] = "  "
            os.environ["LOCALAPPDATA"] = "wc_localappdata"
        return str(self._fn()).replace("\\", "/")

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run

"""twin for hermes_cli/config.py:get_config_value.

Fixtures are "MODE|KEY|ENVVAL|CFG_JSON" (ENVVAL "-1" = missing).
Patches load_config, get_env_value, read_env_setting and
agent.redact._redact_enabled; captures stdout + SystemExit code.
Pack "<exit>:<stdout without trailing newline>".
"""
import io
import json
from contextlib import redirect_stdout

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/config.py"
    PY_FN = "get_config_value"
    C_FN = "config_get_config_value_core"

    def call(self, inp, inputs, idx=0):
        mode, rest = inp.split("|", 1)
        key, rest = rest.split("|", 1)
        envval, cfg_s = rest.split("|", 1)
        cfg = json.loads(cfg_s)
        env_value = None if envval == "-1" else envval
        import agent.redact as redact_mod
        import hermes_cli.config_env_routing as routing_mod
        saved = (self._mod.load_config, self._mod.get_env_value,
                 routing_mod.read_env_setting, redact_mod._redact_enabled)
        self._mod.load_config = lambda: cfg
        self._mod.get_env_value = lambda k: env_value
        routing_mod.read_env_setting = lambda k: env_value
        redact_mod._redact_enabled = lambda: mode != "noact"
        buf = io.StringIO()
        code = 0
        try:
            with redirect_stdout(buf):
                self._fn(key, as_json=(mode == "json"), raw=(mode == "raw"))
        except SystemExit as e:
            code = e.code if isinstance(e.code, int) else 1
        finally:
            (self._mod.load_config, self._mod.get_env_value,
             routing_mod.read_env_setting, redact_mod._redact_enabled) = saved
        out = buf.getvalue()
        if out.endswith("\n"):
            out = out[:-1]
        return "%d:%s" % (code, out)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run

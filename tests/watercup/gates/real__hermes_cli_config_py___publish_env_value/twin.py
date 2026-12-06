"""twin for hermes_cli/config.py:_publish_env_value.

Fixtures "KEY|VALUE|SCOPE|ROUTED|LAUNCH" ("-" = None). Patches
secret_scope accessors + is_launch_only_env_key; packs scope dump and
the resulting environ value for KEY (pre-set to "pre").
"""
import json
import os

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/config.py"
    PY_FN = "_publish_env_value"
    C_FN = "cfg_publish_env_value_core"

    def call(self, inp, inputs, idx=0):
        key, val_s, scope_s, routed_s, launch_s = inp.split("|", 4)
        scope = None if scope_s == "-" else json.loads(scope_s)
        import agent.secret_scope as ss
        saved = (ss.current_secret_scope, ss.serves_routed_profile,
                 self._mod.is_launch_only_env_key)
        ss.current_secret_scope = lambda: scope
        ss.serves_routed_profile = lambda: routed_s == "1"
        self._mod.is_launch_only_env_key = lambda k: launch_s == "1"
        os.environ[key] = "pre"
        try:
            self._fn(key, None if val_s == "-" else val_s)
        finally:
            (ss.current_secret_scope, ss.serves_routed_profile,
             self._mod.is_launch_only_env_key) = saved
        after = os.environ.get(key, "<unset>")
        return "%s|%s" % (json.dumps(scope) if scope is not None else "none", after)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run

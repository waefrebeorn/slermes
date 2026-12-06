"""twin for hermes_cli/config.py:unset_config_value.

Fixtures "KEY|CFG|MANAGED|KEYMANAGED|ENVKIND|ENVFOUND|TERMENV".
Patches managed checks, env removers and the config reader/writer;
packs "<exit>|<cfg dump>". ENVKIND is informational for the twin (the
LIVE fn decides its own branch; fixtures keep env branches aligned).
"""
import copy
import io
import json
from contextlib import redirect_stdout, redirect_stderr
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/config.py"
    PY_FN = "unset_config_value"
    C_FN = "config_unset_config_value_core"

    def call(self, inp, inputs, idx=0):
        parts = inp.split("|", 6)
        key, cfg_s = parts[0], parts[1]
        managed, key_managed = parts[2] == "1", parts[3] == "1"
        env_found, term_env = parts[5] == "1", parts[6] == "1"
        cfg = json.loads(cfg_s)
        saved = {
            "is_managed": self._mod.is_managed,
            "exit_if": self._mod._exit_if_key_managed,
            "req": self._mod.require_readable_config_before_write,
            "write": self._mod._write_user_config,
            "dest": self._mod.get_config_path,
        }
        self._mod.is_managed = lambda: managed
        def _exit_if(k, action):
            if key_managed:
                raise SystemExit(1)
        self._mod._exit_if_key_managed = _exit_if
        self._mod.require_readable_config_before_write = lambda p=None: cfg
        written = {}
        self._mod._write_user_config = lambda path, data: written.update({"data": copy.deepcopy(data)})
        self._mod.get_config_path = Path
        import hermes_cli.credential_lifecycle as cl
        import hermes_cli.config_env_routing as routing
        saved_cl = cl.remove_provider_env_credential
        saved_rs = routing.remove_env_setting
        saved_rev = self._mod.remove_env_value
        cl.remove_provider_env_credential = lambda k: {"found": env_found}
        routing.remove_env_setting = lambda k: env_found
        self._mod.remove_env_value = lambda k: term_env
        buf = io.StringIO()
        code = 0
        try:
            with redirect_stdout(buf), redirect_stderr(buf):
                self._fn(key)
        except SystemExit as e:
            code = e.code if isinstance(e.code, int) else 1
        finally:
            self._mod.is_managed = saved["is_managed"]
            self._mod._exit_if_key_managed = saved["exit_if"]
            self._mod.require_readable_config_before_write = saved["req"]
            self._mod._write_user_config = saved["write"]
            self._mod.get_config_path = saved["dest"]
            cl.remove_provider_env_credential = saved_cl
            routing.remove_env_setting = saved_rs
            self._mod.remove_env_value = saved_rev
        final = written.get("data", cfg)
        return "%d|%s" % (code, json.dumps(final))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run

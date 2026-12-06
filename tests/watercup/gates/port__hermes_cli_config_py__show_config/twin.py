"""twin for hermes_cli/config.py:show_config (config_show impl).

Fixtures are one JSON params object mirroring the harness core args.
Patches load_config/get_env_value/load_env/get_anthropic_key/
get_config_path/get_env_path/get_project_root/managed_scope/
active_personalityNow skill discovery; captures stdout.
"""
import io
import json
from contextlib import redirect_stdout
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/config_show.py"
    PY_FN = "show_config"
    C_FN = "config_show_config_core"

    def call(self, inp, inputs, idx=0):
        params = json.loads(inp)
        cfg = params.get("cfg") or {}
        envdict = params.get("env") or {}
        paths = params.get("paths") or {}
        saved = {}

        def patch(mod, name, value):
            saved[(id(mod), name)] = getattr(mod, name)
            setattr(mod, name, value)

        import hermes_cli.config as _cfgmod
        self._cfgmod = _cfgmod
        patch(_cfgmod, "load_config", lambda: cfg)
        patch(_cfgmod, "get_env_value", lambda k: envdict.get(k))
        patch(_cfgmod, "load_env", lambda: ({"HERMES_MAX_ITERATIONS": params["ghost"]} if params.get("ghost") is not None else {}))
        patch(_cfgmod, "get_config_path", lambda: Path(paths.get("config", "")))
        patch(_cfgmod, "get_env_path", lambda: Path(paths.get("env", "")))
        patch(_cfgmod, "get_project_root", lambda: Path(paths.get("root", "")))
        import hermes_cli.config_show as show_mod
        import hermes_cli.personality as pers_mod
        import hermes_cli.auth as auth_mod
        patch(auth_mod, "get_anthropic_key", lambda: params.get("anthropic"))
        patch(pers_mod, "active_personality_name", lambda c: params.get("personality"))
        patch(show_mod.managed_scope, "managed_config_keys", lambda: set(params.get("managed_keys") or []))
        patch(show_mod.managed_scope, "load_managed_env", lambda: set(params.get("managed_env") or []))
        patch(show_mod.managed_scope, "get_managed_dir", lambda: params.get("managed_dir") or "")
        import agent.skill_utils as skill_utils
        patch(skill_utils, "discover_all_skill_config_vars", lambda: [{"key": v.get("key", ""), "skill": v.get("skill", "")} for v in (params.get("skill_vars") or [])])
        patch(skill_utils, "resolve_skill_config_values", lambda vars_: {v.get("key", ""): v.get("value", "") for v in (params.get("skill_vars") or [])})
        import hermes_cli.profiles_run_elsewhere as pre
        patch(pre, "keys_note_for_this_home", lambda: params.get("note") or "")
        buf = io.StringIO()
        try:
            with redirect_stdout(buf):
                self._fn()
        finally:
            for (mod_id, name), val in saved.items():
                pass
            # restore via module objects
            _m = self._cfgmod
            _m.load_config = saved[(id(_m), "load_config")]
            _m.get_env_value = saved[(id(_m), "get_env_value")]
            _m.load_env = saved[(id(_m), "load_env")]
            _m.get_config_path = saved[(id(_m), "get_config_path")]
            _m.get_env_path = saved[(id(_m), "get_env_path")]
            _m.get_project_root = saved[(id(_m), "get_project_root")]
            auth_mod.get_anthropic_key = saved[(id(auth_mod), "get_anthropic_key")]
            pers_mod.active_personality_name = saved[(id(pers_mod), "active_personality_name")]
            show_mod.managed_scope.managed_config_keys = saved[(id(show_mod.managed_scope), "managed_config_keys")]
            show_mod.managed_scope.load_managed_env = saved[(id(show_mod.managed_scope), "load_managed_env")]
            show_mod.managed_scope.get_managed_dir = saved[(id(show_mod.managed_scope), "get_managed_dir")]
            pre.keys_note_for_this_home = saved[(id(pre), "keys_note_for_this_home")]
            skill_utils.discover_all_skill_config_vars = saved[(id(skill_utils), "discover_all_skill_config_vars")]
            skill_utils.resolve_skill_config_values = saved[(id(skill_utils), "resolve_skill_config_values")]
        return buf.getvalue()

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run

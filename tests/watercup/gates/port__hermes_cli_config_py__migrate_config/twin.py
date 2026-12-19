"""twin for hermes_cli/config.py:migrate_config.

Patches every subcall on the config module (and the migrations module
for run_migrations/disable_suspicious_mcp_servers, imported lazily)
with fixture verdicts; captures stdout. Pack mirrors the harness:
"<stdout>\x1f<results>\x1f<persisted>|<persist cfg>".
"""
import copy
import io
import json
from contextlib import redirect_stdout

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/config.py"
    PY_FN = "migrate_config"
    C_FN = "config_migrate_config_core"

    def call(self, inp, inputs, idx=0):
        p = json.loads(inp)
        mod = self._mod
        persisted = {}

        def fake_persist(cfg):
            persisted["cfg"] = copy.deepcopy(cfg)

        def fake_warn_toolsets(config, results, quiet):
            results["warnings"].extend(p.get("toolset_warn") or [])

        def fake_disable(config, results, quiet, effects=None):
            results["warnings"].extend(p.get("mcp_warn") or [])

        def fake_run_migrations(current_ver, results, quiet, config=None, effects=None,
                                unversioned=False, config_only=False, stop_at_failure=True):
            results["warnings"].extend(p.get("mig_warn") or [])
            failed = p.get("mig_failed", 0)
            return failed or None

        def fake_sanitize():
            if p.get("sanitize", 0) < 0:
                raise RuntimeError("sanitize boom")
            return p.get("sanitize", 0)

        import hermes_cli.config_migrations as mig_mod
        import hermes_cli.config_version_stamp as vs_mod
        saved = {}

        def patch(m, name, value):
            saved[(id(m), name)] = getattr(m, name)
            setattr(m, name, value)

        stamp = p.get("stamp", -1)
        latest = p.get("latest", 0)
        patch(mod, "stamp_missing_config", lambda: None)
        patch(mod, "read_config_version_stamp", lambda raise_on_parse_error=False: (None if stamp < 0 else stamp, latest))
        patch(mod, "sanitize_env_file", fake_sanitize)
        patch(mod, "_warn_invalid_platform_toolsets", fake_warn_toolsets)
        patch(mod, "get_missing_env_vars", lambda required_only=False: p.get("missing_env") or [])
        patch(mod, "get_missing_config_fields", lambda: p.get("missing_fields") or [])
        patch(mod, "get_missing_skill_config_vars", lambda: p.get("skill_vars") or [])
        patch(mod, "read_raw_config", lambda: copy.deepcopy(p.get("raw") or {}))
        patch(mod, "_persist_migration", fake_persist)
        patch(mod, "_offer_new_optional_env_vars", lambda cv, lv, results: results["warnings"].extend(p.get("offer_warn") or []))
        patch(mod, "_offer_skill_config_vars", lambda sv, results: results["warnings"].extend(p.get("skill_warn") or []))
        patch(mod, "line_input", lambda prompt="": "")
        patch(mod, "masked_secret_prompt", lambda prompt="": "")
        patch(mig_mod, "run_migrations", fake_run_migrations)
        patch(mig_mod, "disable_suspicious_mcp_servers", fake_disable)
        patch(mig_mod, "support_floor_message", _floor_msg(p))
        patch(mod, "newer_stamp_message", lambda s: _newer_msg(s, latest))
        buf = io.StringIO()
        try:
            with redirect_stdout(buf):
                result = self._fn(interactive=bool(p.get("interactive")), quiet=bool(p.get("quiet")))
        finally:
            for (mid, name), val in saved.items():
                pass
            mod.stamp_missing_config = saved[(id(mod), "stamp_missing_config")]
            mod.read_config_version_stamp = saved[(id(mod), "read_config_version_stamp")]
            mod.sanitize_env_file = saved[(id(mod), "sanitize_env_file")]
            mod._warn_invalid_platform_toolsets = saved[(id(mod), "_warn_invalid_platform_toolsets")]
            mod.get_missing_env_vars = saved[(id(mod), "get_missing_env_vars")]
            mod.get_missing_config_fields = saved[(id(mod), "get_missing_config_fields")]
            mod.get_missing_skill_config_vars = saved[(id(mod), "get_missing_skill_config_vars")]
            mod.read_raw_config = saved[(id(mod), "read_raw_config")]
            mod._persist_migration = saved[(id(mod), "_persist_migration")]
            mod._offer_new_optional_env_vars = saved[(id(mod), "_offer_new_optional_env_vars")]
            mod._offer_skill_config_vars = saved[(id(mod), "_offer_skill_config_vars")]
            mod.line_input = saved[(id(mod), "line_input")]
            mod.masked_secret_prompt = saved[(id(mod), "masked_secret_prompt")]
            mig_mod.run_migrations = saved[(id(mig_mod), "run_migrations")]
            mig_mod.disable_suspicious_mcp_servers = saved[(id(mig_mod), "disable_suspicious_mcp_servers")]
            mig_mod.support_floor_message = saved[(id(mig_mod), "support_floor_message")]
            mod.newer_stamp_message = saved[(id(mod), "newer_stamp_message")]
        ptxt = buf.getvalue()
        pdump = json.dumps(persisted["cfg"]) if persisted else ""
        return "%s\x1f%s\x1f%d|%s" % (ptxt, json.dumps(result), 1 if persisted else 0, pdump)

    def norm(self, c, result):
        c.valstr(result)


def _floor_msg(p):
    home = p.get("display_home") or ""
    return lambda: (
        f"This config predates version 12 (~2 years old) and can no longer be auto-migrated. "
        f"Back up {home}/config.yaml and run `hermes setup` to regenerate, or manually set "
        f"_config_version: 12 after reviewing the changelog.")


def _newer_msg(stamp, latest):
    return (
        f"config.yaml is at version {stamp}, written by a newer Hermes (this build knows up to "
        f"{latest}). No migration runs on it, so this build does not rewrite settings the newer one "
        f"wrote. Update Hermes to migrate it.")


_t = _Twin()
trace = _t.trace
run = _t.run

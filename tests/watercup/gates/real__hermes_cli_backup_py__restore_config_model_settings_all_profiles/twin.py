"""twin: restore_config_model_settings_all_profiles."""
import json as _j, tempfile
from pathlib import Path as _Path
from watercup_twin_runtime import TwinBase
from hermes_cli.backup import _read_raw_yaml_dict as _read_yaml
class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/backup.py"; PY_FN = "restore_config_model_settings_all_profiles"
    C_FN = "restore_config_model_settings_all_profiles"
    def call(self, inp, inputs, idx=0):
        d = _j.loads(inp)
        td = _Path(tempfile.mkdtemp())
        defhome = td / "default"
        proot = defhome / "profiles"
        invok = td / "invoking"; invok.mkdir(parents=True)
        for pname, prof in (d.get("profiles") or {}).items():
            sid = (d.get("snapshots") or {}).get(pname, "snap1")
            if prof.get("snap") is not None:
                sp = proot / pname / "state-snapshots" / sid / "config.yaml"
                sp.parent.mkdir(parents=True, exist_ok=True)
                sp.write_text(prof["snap"], encoding="utf-8")
            if prof.get("live") is not None:
                lp = proot / pname / "config.yaml"
                lp.parent.mkdir(parents=True, exist_ok=True)
                lp.write_text(prof["live"], encoding="utf-8")
        import hermes_cli.profiles as _prof
        _od, _or = _prof._get_default_hermes_home, _prof._get_profiles_root
        _prof._get_default_hermes_home = lambda: defhome
        _prof._get_profiles_root = lambda: proot
        try:
            results = self._fn(d.get("snapshots") or {}, invoking_home=invok)
        finally:
            _prof._get_default_hermes_home, _prof._get_profiles_root = _od, _or
        lives = {pname: _read_yaml(proot / pname / "config.yaml") for pname in (d.get("profiles") or {})}
        return {"results": results, "lives": lives}
    def norm(self, c, result):
        c.valstr(_j.dumps(result, separators=(",", ":"), ensure_ascii=False))
_t = _Twin(); trace = _t.trace; run = _t.run

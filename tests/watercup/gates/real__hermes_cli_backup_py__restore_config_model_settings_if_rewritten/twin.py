"""twin: restore_config_model_settings_if_rewritten."""
import json as _j, tempfile
from pathlib import Path as _Path
from watercup_twin_runtime import TwinBase
from hermes_cli.backup import _read_raw_yaml_dict as _read_yaml
class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/backup.py"; PY_FN = "restore_config_model_settings_if_rewritten"
    C_FN = "restore_config_model_settings_if_rewritten"
    def call(self, inp, inputs, idx=0):
        d = _j.loads(inp)
        td = _Path(tempfile.mkdtemp())
        sid = d.get("snapshot_id", "snap1")
        if d.get("snap") is not None:
            sp = td / "state-snapshots" / sid / "config.yaml"
            sp.parent.mkdir(parents=True, exist_ok=True)
            sp.write_text(d["snap"], encoding="utf-8")
        if d.get("live") is not None:
            (td / "config.yaml").write_text(d["live"], encoding="utf-8")
        result = self._fn(sid, hermes_home=td)
        return [result, _read_yaml(td / "config.yaml")]
    def norm(self, c, result):
        c.valstr(_j.dumps(result, separators=(",", ":"), ensure_ascii=False))
_t = _Twin(); trace = _t.trace; run = _t.run

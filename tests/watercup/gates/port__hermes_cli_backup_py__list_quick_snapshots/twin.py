"""twin for hermes_cli/backup.py:list_quick_snapshots."""
import json
import os
from watercup_twin_runtime import TwinBase


def _make_fixture():
    """Mirror harness.c's make_fixture(): same tree in the same sandbox home."""
    home = os.environ.get("SLERMES_HOME") or os.environ.get("HERMES_HOME")
    if not home:
        return
    root = os.path.join(home, "state-snapshots")
    for name in ("snap-b", "snap-a", "snap-d", ".hidden", "snap-c.partial"):
        os.makedirs(os.path.join(root, name), exist_ok=True)
    with open(os.path.join(root, "snap-b", "manifest.json"), "w", encoding="utf-8") as fh:
        fh.write('{"id":"snap-b","file_count":2,"total_size":30}')
    with open(os.path.join(root, "snap-a", "manifest.json"), "w", encoding="utf-8") as fh:
        fh.write("{not json")


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/backup.py"
    PY_FN = "list_quick_snapshots"
    C_FN = "hermes_cli_backup_list_quick_snapshots"

    def call(self, inp, inputs, idx=0):
        _make_fixture()
        # Only `limit` is varied; hermes_home keeps its default (None ->
        # get_hermes_home()), which is the sandbox home both sides share.
        return self._fn(int(str(inp).strip() or 0))

    def norm(self, c, result):
        # The port answers compact JSON; the live fn answers a list of dicts.
        c.valstr(json.dumps(result, separators=(",", ":")))


_t = _Twin()
trace = _t.trace
run = _t.run

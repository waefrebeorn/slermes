"""twin for hermes_cli/config.py:get_container_exec_info.

Fixtures mirror the harness (file content / MISSING / DEV1 prefix);
get_hermes_home patched to "." and the file written in the twin cwd.
"""
import os
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/config.py"
    PY_FN = "get_container_exec_info"
    C_FN = "cfg_get_container_exec_info"

    def call(self, inp, inputs, idx=0):
        dev1 = False
        content = inp
        if content.startswith("DEV1\n"):
            dev1 = True
            content = content[5:]
        target = Path(".container-mode")
        try:
            target.unlink()
        except OSError:
            pass
        if content != "MISSING":
            if content.startswith("BOM:"):
                target.write_bytes(b"\xef\xbb\xbf" + content[4:].encode("utf-8"))
            else:
                target.write_text(content, encoding="utf-8")
        saved_dev = os.environ.pop("HERMES_DEV", None)
        if dev1:
            os.environ["HERMES_DEV"] = "1"
        saved_home = self._mod.get_hermes_home
        self._mod.get_hermes_home = lambda: Path(".")
        try:
            result = self._fn()
        finally:
            self._mod.get_hermes_home = saved_home
            os.environ.pop("HERMES_DEV", None)
            if saved_dev is not None:
                os.environ["HERMES_DEV"] = saved_dev
        if result is None:
            return "none"
        import json
        return json.dumps(result)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run

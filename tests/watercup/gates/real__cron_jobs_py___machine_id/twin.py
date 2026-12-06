"""twin for cron/jobs.py:_machine_id."""
import json
import tempfile
import uuid
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "cron/jobs.py"
    PY_FN = "_machine_id"
    C_FN = "cronjobs_machine_id_core"

    def call(self, inp, inputs, idx=0):
        import os as _os
        saved = _os.environ.get("HERMES_MACHINE_ID")
        try:
            if inp:
                _os.environ["HERMES_MACHINE_ID"] = inp
            else:
                _os.environ.pop("HERMES_MACHINE_ID", None)
            r = self._fn()
            if not inp.strip() and ":" in r:
                r = r.rsplit(":", 1)[0].lower() + ":P"
            return r
        finally:
            if saved is None:
                _os.environ.pop("HERMES_MACHINE_ID", None)
            else:
                _os.environ["HERMES_MACHINE_ID"] = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run

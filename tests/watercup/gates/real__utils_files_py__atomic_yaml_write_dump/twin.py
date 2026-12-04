"""twin for utils/files.py:atomic_yaml_write -- the yaml.safe_dump half (document as JSON)."""
import json

import yaml

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "utils/files.py"
    PY_FN = "atomic_yaml_write"
    C_FN = "yaml_dump_json"

    def call(self, inp, inputs, idx=0):
        doc = json.loads(inp)
        return yaml.safe_dump(doc, sort_keys=False, default_flow_style=False)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run

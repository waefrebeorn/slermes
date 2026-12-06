"""twin for hermes_cli/config.py:_strip_dotted_keys.

Fixtures are "CFG_JSON|KEYS_JSON_ARRAY". LIVE mutates and returns
(cfg, stripped_set); pack sorted stripped for determinism.
"""
import json

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/config.py"
    PY_FN = "_strip_dotted_keys"
    C_FN = "config_py_strip_dotted_keys"

    def call(self, inp, inputs, idx=0):
        cfg_s, keys_s = inp.split("|", 1)
        cfg = json.loads(cfg_s)
        keys = set(json.loads(keys_s))
        out_cfg, stripped = self._mod._strip_dotted_keys(cfg, keys)
        return json.dumps(out_cfg) + "|" + json.dumps(sorted(stripped))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run

"""twin for agent/skill_utils.py:yaml_load.

safe_load is the reference's own loader; the cup is canonical JSON with sorted keys, so a type
change (a quoted '96000' arriving as a number) is visible in the text, not just in a boolean.
"""
import base64
import json

from watercup_twin_runtime import TwinBase


def _key_text(k):
    """The key's JSON text: json.dumps turns True into "true" and 1 into "1".

    sort_keys=True cannot be used here: ruamel resolves bare `y:`/`on:` keys to BOOLEANS, so a
    document can mix bool and str keys and json.dumps raises TypeError. Both sides therefore sort
    by the canonical key TEXT -- which is also what the port emits.
    """
    if isinstance(k, bool):
        return "true" if k else "false"
    if isinstance(k, int):
        return str(k)
    if k is None:
        return "null"
    return str(k)


def _canon(v):
    if isinstance(v, dict):
        items = sorted(v.items(), key=lambda kv: _key_text(kv[0]))
        return "{" + ",".join(json.dumps(_key_text(k), ensure_ascii=False) + ":" + _canon(val)
                              for k, val in items) + "}"
    if isinstance(v, (list, tuple)):
        return "[" + ",".join(_canon(x) for x in v) + "]"
    if isinstance(v, bool):
        return "true" if v else "false"
    if v is None:
        return "null"
    if isinstance(v, float):
        return repr(v)
    if isinstance(v, int):
        return str(v)
    return json.dumps(v, ensure_ascii=False)


class _Twin(TwinBase):
    PY_MODULE = "agent/skill_utils.py"
    PY_FN = "yaml_load"
    C_FN = "skill_yaml_load"

    def call(self, inp, inputs, idx=0):
        text = base64.b64decode(inp).decode("utf-8")
        try:
            v = self._mod.yaml_load(text)
        except Exception:
            return "null"
        return _canon(v)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run

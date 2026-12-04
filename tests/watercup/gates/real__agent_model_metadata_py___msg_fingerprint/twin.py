"""twin for agent/model_metadata.py:_msg_fingerprint (value as JSON text).

Python fingerprints a string as ("s", id(s)) -- an address. The gate publishes the
string's first-appearance index in the pin list instead, which is what the C port emits,
so both sides are comparable while the tree shape, key ORDER, list/tuple and int/float
distinctions are all still measured exactly.
"""
import json

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/model_metadata.py"
    PY_FN = "_msg_fingerprint"
    C_FN = "mm_msg_fingerprint"

    def call(self, inp, inputs, idx=0):
        value = json.loads(inp)
        pins = []
        fp = self._mod._msg_fingerprint(value, pins)
        index = {}
        by_id = {}
        for s in pins:
            if s not in index:
                index[s] = len(index)
            if id(s) not in by_id:
                by_id[id(s)] = index[s]

        def canon(x):
            if x is None or x is True or x is False:
                return x
            if isinstance(x, tuple):
                head = x[0]
                if head == "s":
                    return ["s", by_id.get(x[1], 0)]
                if head == "n":
                    return ["n", x[1], x[2]]
                if head == "d":
                    return ["d", [[canon(k), canon(v)] for k, v in x[1]]]
                if head == "l":
                    return ["l", [canon(v) for v in x[1]]]
            return x

        return json.dumps(canon(fp), separators=(",", ":"), ensure_ascii=False)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run

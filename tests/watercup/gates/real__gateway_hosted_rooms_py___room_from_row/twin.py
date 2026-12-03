"""twin for gateway/hosted_rooms.py:_room_from_row."""
import json as _json
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/hosted_rooms.py"
    PY_FN = "_room_from_row"
    C_FN = "_room_from_row"

    def call(self, inp, inputs, idx=0):
        """Build the row the DB holds: members_json is a TEXT column.

        The fixture carries it as a real list because a Windows command line eats the escapes of a
        nested JSON string (measured on _event_from_row: the port answered "actor": null). Both
        sides make the same conversion.
        """
        obj = _json.loads(inp)
        row = dict(obj.get("row") or {})
        for col in ("members_json",):
            if col in row and not isinstance(row[col], str):
                row[col] = _json.dumps(row[col])
        return self._fn(row, idempotent=bool(obj.get("idempotent", False)))

    def norm(self, c, result):
        # json.dumps with the defaults is the text the C port must reproduce byte for byte.
        c.valstr(_json.dumps(result))


_t = _Twin()
trace = _t.trace
run = _t.run

"""twin for gateway/hosted_rooms.py:_event_from_row (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "gateway/hosted_rooms.py"
    PY_FN = "_event_from_row"
    C_FN = "_event_from_row"

    def call(self, inp, inputs, idx=0):
        """Build the row the DB would hold: actor_json/payload_json are TEXT columns.

        The fixture carries them as real objects because a Windows command line cannot hand the
        harness a nested escaped string without eating the escapes (measured: the C side saw the
        unescaped form and answered `"actor": null`). Both sides make the same conversion here.
        """
        import json as _json
        obj = _json.loads(inp)
        row = dict(obj.get("row") or {})
        for col in ("actor_json", "payload_json"):
            if col in row and not isinstance(row[col], str):
                row[col] = _json.dumps(row[col])
        return self._fn(row, idempotent=bool(obj.get("idempotent", False)))

    def norm(self, c, result):
        import inspect as _ic
        if _ic.iscoroutine(result):
            import asyncio as _aio
            result = _aio.run(result)
        # _event_from_row returns a dict; json.dumps with the defaults (", " / ": ", ensure_ascii)
        # is the text the C port must reproduce byte for byte -- str(dict) would use single quotes.
        import json as _json
        c.valstr(_json.dumps(result))


_t = _Twin()
trace = _t.trace
run = _t.run

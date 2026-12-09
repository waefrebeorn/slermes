'''twin for gateway/outbound/send.py:_media_caption_split.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/outbound/send.py"
    PY_FN = "_media_caption_split"
    C_FN = "gws_media_caption_split_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("gateway.outbound.send")
        _media = [(m[0], m[1]) for m in (fx.get("media_files") or [])]
        cap, rest = mod._media_caption_split(fx.get("text"), _media, max_caption_len=fx.get("max_caption_len") or 0)
        return "%s|%s" % ("null" if cap is None else cap, rest)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run

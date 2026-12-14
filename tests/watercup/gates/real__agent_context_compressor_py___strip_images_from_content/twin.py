"""twin for agent/context_compressor.py:_strip_images_from_content.

Contract mirrored from the reference: the SAME object comes back when the content carries
no image part (the function returns `content` whenever _replace_image_parts yields None);
otherwise a new content whose image parts became text placeholders. The cup is
"same" or "new|<compact json>" so identity itself is under test.
"""
import json

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/context_compressor.py"
    PY_FN = "_strip_images_from_content"
    C_FN = "strip_images_from_content"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        content = fx.get("content")
        r = self._fn(content)
        if r is content:
            return "same"
        return "new|" + json.dumps(r, separators=(",", ":"), ensure_ascii=False)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run

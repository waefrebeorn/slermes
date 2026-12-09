'''twin for hermes_cli/curses_ui.py:format_radio_item_ansi (color gated).'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/curses_ui.py"
    PY_FN = "format_radio_item_ansi"
    C_FN = "cu_format_radio_item_ansi_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.curses_ui")
        import importlib as _il
        colors_mod = _il.import_module("hermes_cli.colors")
        orig = getattr(colors_mod, "should_use_color", None)
        if orig is not None:
            colors_mod.should_use_color = lambda: bool(fx.get("use_color"))
        try:
            item = fx.get("item")
            if isinstance(item, list):
                item = [tuple(seg) for seg in item]
            return mod.format_radio_item_ansi(item)
        finally:
            if orig is not None:
                colors_mod.should_use_color = orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run

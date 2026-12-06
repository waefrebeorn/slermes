"""twin for hermes_cli/cli_terminal_input.py:_should_auto_attach_clipboard_image_on_paste."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/cli_terminal_input.py"
    PY_FN = "_should_auto_attach_clipboard_image_on_paste"
    C_FN = "w17_clitermina_e2aba1_should_auto_attach_clipboard_image"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

'''twin for batch212:_command_script_path.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/shell_hooks.py'
    PY_FN = '_command_script_path'
    C_FN = 'cc212_command_script_path_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        _o1 = mod.split_command_line
        _o2 = mod._SCRIPT_EXTENSIONS
        def _split(cmd):
            if fx.get('split_raises'):
                raise ValueError('bad quoting')
            return _copy.deepcopy(fx.get('parts'))
        mod.split_command_line = _split
        mod._SCRIPT_EXTENSIONS = tuple(fx.get('extensions') or [])
        try:
            return mod._command_script_path(fx.get('command') or '')
        finally:
            mod.split_command_line = _o1
            mod._SCRIPT_EXTENSIONS = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

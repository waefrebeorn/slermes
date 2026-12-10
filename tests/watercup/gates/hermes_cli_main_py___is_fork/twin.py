'''twin for batch77:_is_fork.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/update_cmd_git.py'
    PY_FN = '_is_fork'
    C_FN = 'ug77_is_fork_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        import hermes_cli.update_cmd_git as _ug
        return _ug._is_fork(fx.get('origin_url'))

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

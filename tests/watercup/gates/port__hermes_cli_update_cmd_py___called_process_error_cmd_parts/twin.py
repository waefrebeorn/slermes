'''twin for batch74:_called_process_error_cmd_parts.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/update_cmd.py'
    PY_FN = '_called_process_error_cmd_parts'
    C_FN = 'uc74_cmd_parts_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        import subprocess as _sp
        _k = fx.get('cmd_kind')
        if _k == 'bytes':
            _cmd = bytes.fromhex(fx.get('cmd_hex') or '')
        elif _k == 'none':
            _cmd = None
        elif _k == 'list':
            import copy as _copy
            _cmd = _copy.deepcopy(fx.get('cmd'))
        else:
            _cmd = fx.get('cmd')
        _exc = _sp.CalledProcessError(1, _cmd)
        return self._mod._called_process_error_cmd_parts(_exc)

    def norm(self, c, result):
        import json as _j
        c.valstr(_j.dumps(result))


_t = _Twin()
trace = _t.trace
run = _t.run

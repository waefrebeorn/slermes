'''twin for batch425:_write_gateway_update_exit_code.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/update_cmd_fleet.py'
    PY_FN = '_write_gateway_update_exit_code'
    C_FN = 'cc425_write_exit_code_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types, pathlib as _pl, sys as _sys
        _cap = {}
        _o1 = getattr(mod, 'get_hermes_home', None)
        if _o1 is not None:
            mod.get_hermes_home = lambda: _pl.Path('C:/tmp_home_x')
        _ur = __import__('hermes_cli.update_receipt', fromlist=['committed_success'])
        _o2 = getattr(_ur, 'committed_success', None)
        _ur.committed_success = lambda: bool(fx.get('committed'))
        _fs = __import__('pm.filesystem', fromlist=['durable_write_bytes'])
        _o3 = getattr(_fs, 'durable_write_bytes', None)
        _fs.durable_write_bytes = lambda path, data: _cap.update(v=data.decode('ascii'))
        try:
            mod._write_gateway_update_exit_code(bool(fx.get('ok')))
            return _cap.get('v', '')
        finally:
            if _o1 is not None:
                mod.get_hermes_home = _o1
            if _o2 is not None:
                _ur.committed_success = _o2
            if _o3 is not None:
                _fs.durable_write_bytes = _o3

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

'''twin for batch374:_install_choice_from_env.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/gateway_windows.py'
    PY_FN = '_install_choice_from_env'
    C_FN = 'cc374_install_choice_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import os as _os
        _name = fx.get('name') or 'HERMES_TEST_CHOICE'
        _saved = _os.environ.get(_name)
        if fx.get('env_value') is None:
            _os.environ.pop(_name, None)
        else:
            _os.environ[_name] = fx.get('env_value')
        try:
            _r = mod._install_choice_from_env(_name)
            return str(_r) if _r is not None else 'None'
        finally:
            if _saved is None:
                _os.environ.pop(_name, None)
            else:
                _os.environ[_name] = _saved

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

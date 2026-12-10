'''twin for batch207:claude_code_credentials_path.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/anthropic_credentials.py'
    PY_FN = 'claude_code_credentials_path'
    C_FN = 'cc207_claude_code_path_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import os as _os, pathlib as _pl
        from unittest.mock import patch as _patch
        _env = {}
        if fx.get('env_override') is not None:
            _env['CLAUDE_CONFIG_DIR'] = fx['env_override']
        _o1 = _pl.Path.home
        _pl.Path.home = classmethod(lambda cls: _pl.Path(fx.get('home') or ''))
        try:
            with _patch.dict(_os.environ, _env, clear=True):
                return str(mod.claude_code_credentials_path())
        finally:
            _pl.Path.home = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

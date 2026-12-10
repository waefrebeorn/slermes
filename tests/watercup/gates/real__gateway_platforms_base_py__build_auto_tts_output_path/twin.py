'''twin for batch243:build_auto_tts_output_path.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/platforms/base.py'
    PY_FN = 'build_auto_tts_output_path'
    C_FN = 'cc243_build_tts_path_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import tools.tts_tool as _tt, tempfile as _tf
        _o1 = getattr(_tt, 'wants_opus_voice', None)
        _o2 = _tf.gettempdir
        _o3 = getattr(mod, 'uuid', None)
        class _FakeUUID:
            class _U:
                hex = ''
            @staticmethod
            def uuid4():
                _u = _FakeUUID._U()
                _u.hex = (fx.get('uuid12') or '') + '00000000000000000000'
                return _u
        if _o1 is not None:
            _tt.wants_opus_voice = lambda name: bool(fx.get('wants_opus'))
        _tf.gettempdir = lambda: fx.get('tmpdir') or ''
        if _o3 is not None:
            mod.uuid = _FakeUUID
        try:
            return mod.build_auto_tts_output_path(fx.get('platform_value') or '')
        finally:
            if _o1 is not None:
                _tt.wants_opus_voice = _o1
            _tf.gettempdir = _o2
            if _o3 is not None:
                mod.uuid = _o3

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run

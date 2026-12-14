'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/relay/adapter_discord_interaction.py'
    PY_FN='_discord_interaction_to_event'
    C_FN='cc738_discord_interaction_to_event_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types
        _r=mod.RelayDiscordInteractionMixin._discord_interaction_to_event(_types.SimpleNamespace(),_types.SimpleNamespace(body=b'not json'))
        return 'None' if _r is None else str(_r)

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run

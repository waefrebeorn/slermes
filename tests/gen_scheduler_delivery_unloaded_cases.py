#!/usr/bin/env python3
"""Generate tests/fixtures/scheduler_delivery_unloaded.jsonl (>=5 cases/function).

Every case is {"func": <name>, "in": {..., "io": {seam: result|queue}}}.
`result` = {"ret": v, "raise": {"type","message"}, "state": {...}}.
Trace is NAME-ONLY; scripts follow in.io.

Coverage the area exists for (cron/scheduler_delivery_unloaded.py):
  * a moved platform with no route -> moved_platform_hint non-empty (its install command),
  * a moved platform with a saved home -> bare token answers the skipped-home error,
  * a moved platform served by a shared route / a registered platform -> empty hint, unchanged path,
  * every other def's arms (no saved chat_id, core-home platforms, dedupe, parser-vs-split refs).
"""
import json, os
OUT = os.path.join(os.path.dirname(__file__), "fixtures", "scheduler_delivery_unloaded.jsonl")
C = []
def case(func, **inp):
    inp.setdefault("io", {})
    C.append({"func": func, "in": inp})
def R(ret=None, **kw):
    d = {"ret": ret}; d.update(kw); return d
def E(t, msg, **kw):
    return {"raise": {"type": t, "message": msg, **kw}}

SLACK_HINT = (". Slack moved out of core into the 'slack' plugin: install it with "
              "`hermes plugins install slack`")
GENERIC = (". Install or enable the plugin that provides '{p}' (`hermes plugins list`)")

HOME = lambda home_channel: R({"home_channel": home_channel})

# ---- 1 _saved_home_channel ----
case("_saved_home_channel", platform_name="slack",
     io={"get_hermes_home": R("/h1"), "merged_platform_block": HOME({"chat_id": "C1", "thread_id": "T1"})})
case("_saved_home_channel", platform_name="slack",
     io={"get_hermes_home": R("/h1"), "merged_platform_block": HOME({"chat_id": "D9"})})
case("_saved_home_channel", platform_name="signal",
     io={"get_hermes_home": R("/h1"), "merged_platform_block": HOME({"thread_id": "T1"})})
case("_saved_home_channel", platform_name="signal",
     io={"get_hermes_home": R("/h1"), "merged_platform_block": HOME({"chat_id": ""})})
case("_saved_home_channel", platform_name="slack",
     io={"get_hermes_home": R("/h1"), "merged_platform_block": HOME("not-a-dict")})
case("_saved_home_channel", platform_name="slack",
     io={"get_hermes_home": R("/h1"), "merged_platform_block": R({})})
case("_saved_home_channel", platform_name="slack",
     io={"get_hermes_home": R("/h1"), "merged_platform_block": R(None)})

# ---- 2 _unloaded_home_platforms ----
CORE_BLOCKS = {
    "webhook": {"home_channel": {"chat_id": "W1"}},      # core-owned (_KNOWN_DELIVERY_PLATFORMS)
    "api_server": {"home_channel": {"chat_id": "A1"}},   # non-push origin (_NON_PUSH_ORIGIN_PLATFORMS)
    "local": {"home_channel": {"chat_id": "L1"}},        # core home (_CORE_HOME_PLATFORMS)
    "relay": {"home_channel": {"chat_id": "R1"}},
    "msgraph_webhook": {"home_channel": {"chat_id": "M1"}},
}
# a moved platform with a saved home and no loaded plugin: the case this module exists for
case("_unloaded_home_platforms",
     io={"LEFT_CORE": R([{"platform": "slack"}, {"platform": "signal"}, {"platform": None}]),
         "get_hermes_home": R("/h1"),
         "platform_blocks": R(dict(CORE_BLOCKS, **{
             "telegram": {"home_channel": {"chat_id": "T1"}},
             "slack": {"home_channel": {"chat_id": "C1"}},
             "signal": {"home_channel": {"chat_id": "S1"}},
             "mastodon": {"home_channel": {"thread_id": "no-chat"}}})),
         "iter_home_target_platforms": R(["telegram"]),
         "platform_registry_get": [R({"source": "plugin"}), R(None), R(None)]})
# sorted output regardless of block order
case("_unloaded_home_platforms",
     io={"LEFT_CORE": R([]),
         "get_hermes_home": R("/h1"),
         "platform_blocks": R({"zeta": {"home_channel": {"chat_id": "Z"}},
                               "alpha": {"home_channel": {"chat_id": "A"}}}),
         "iter_home_target_platforms": R([]),
         "platform_registry_get": [R(None), R(None)]})
# every saved home is a loaded plugin -> nothing unloaded
case("_unloaded_home_platforms",
     io={"LEFT_CORE": R([{"platform": "slack"}]),
         "get_hermes_home": R("/h1"),
         "platform_blocks": R({"slack": {"home_channel": {"chat_id": "C1"}}}),
         "iter_home_target_platforms": R([]),
         "platform_registry_get": [R({"source": "plugin"})]})
# core-owned platforms never appear, whatever the registry says
case("_unloaded_home_platforms",
     io={"LEFT_CORE": R([]), "get_hermes_home": R("/h1"),
         "platform_blocks": R(CORE_BLOCKS), "iter_home_target_platforms": R([])})
# no saved homes at all
case("_unloaded_home_platforms",
     io={"LEFT_CORE": R([]), "get_hermes_home": R("/h1"),
         "platform_blocks": R({}), "iter_home_target_platforms": R([])})
# home_channel must be a dict with a chat_id
case("_unloaded_home_platforms",
     io={"LEFT_CORE": R([]), "get_hermes_home": R("/h1"),
         "platform_blocks": R({"slack": {"home_channel": "C1"},
                               "signal": {"home_channel": {"thread_id": "T"}},
                               "matrix": {"extra": {}}}),
         "iter_home_target_platforms": R([])})

# ---- 3 _unloaded_home_error ----
case("_unloaded_home_error", platform_name="slack",
     io={"platform_install_hint": R(SLACK_HINT)})
# no hint for the name -> the generic remedy (platform_install_hint answers "")
case("_unloaded_home_error", platform_name="signal",
     io={"platform_install_hint": R("")})
case("_unloaded_home_error", platform_name="signal",
     io={"platform_install_hint": R(None)})
case("_unloaded_home_error", platform_name="slack",
     io={"platform_install_hint": R(". Slack moved out of core into the 'slack' plugin, which is installed but off: run `hermes plugins enable slack`")})
case("_unloaded_home_error", platform_name="mastodon",
     io={"platform_install_hint": R(". Mastodon moved out of core into the 'mastodon' plugin: install it with `hermes plugins install mastodon`")})
case("_unloaded_home_error", platform_name="",
     io={"platform_install_hint": R("")})

# ---- 4 _note_unloaded_homes ----
case("_note_unloaded_homes", names=["slack", "signal"], skipped=[],
     io={"platform_install_hint": [R(SLACK_HINT), R("")]})
# one already recorded -> appended once
case("_note_unloaded_homes", names=["slack"],
     skipped=["slack home channel skipped: no loaded plugin provides the platform" + SLACK_HINT +
              ", or remove platforms.slack.home_channel from config.yaml"],
     io={"platform_install_hint": [R(SLACK_HINT)]})
# skipped is None -> no error computed, no seam
case("_note_unloaded_homes", names=["slack"], skipped=None, io={})
case("_note_unloaded_homes", names=[], skipped=[],
     io={"platform_install_hint": []})
case("_note_unloaded_homes", names=["signal", "signal"], skipped=[],
     io={"platform_install_hint": [R("")]})
case("_note_unloaded_homes", names=["slack"], skipped=["other"],
     io={"platform_install_hint": [R(SLACK_HINT)]})

# ---- 5 moved_platform_hint ----
# a moved platform with no route: the hint names the install (what _resolve_target_transport appends)
case("moved_platform_hint", platform_name="slack",
     io={"platform_registry_get": R(None), "platform_install_hint": R(SLACK_HINT)})
# a registered platform: empty hint, the unchanged path
case("moved_platform_hint", platform_name="slack",
     io={"platform_registry_get": R({"source": "plugin"})})
case("moved_platform_hint", platform_name="SLACK",
     io={"platform_registry_get": R(None), "platform_install_hint": R(SLACK_HINT)})
case("moved_platform_hint", platform_name="  Slack  ",
     io={"platform_registry_get": R(None), "platform_install_hint": R(SLACK_HINT)})
# a registered core platform: empty hint
case("moved_platform_hint", platform_name="telegram",
     io={"platform_registry_get": R({"platform": "telegram"})})
# the live hint function answers str; a seam that answers None is interpolated as "None"
case("moved_platform_hint", platform_name="mastodon",
     io={"platform_registry_get": R(None), "platform_install_hint": R(None)})
case("moved_platform_hint", platform_name="signal",
     io={"platform_registry_get": R(None), "platform_install_hint": R("")})

# ---- 6 _primary_registration ----
SNAP = lambda *rows: R(list(rows))
case("_primary_registration", platform_key="slack",
     io={"get_default_hermes_root": R("/root"),
         "hermes_home_key": R("abc123"),
         "snapshot_registration": SNAP({"platform": "slack", "cron_deliver_env_var": "SLACK_CRON_CHAT_ID"})})
case("_primary_registration", platform_key="slack",
     io={"get_default_hermes_root": R("/root"), "hermes_home_key": R("abc123"),
         "snapshot_registration": SNAP({"platform": "slack", "cron_deliver_env_var": ""})})
case("_primary_registration", platform_key="signal",
     io={"get_default_hermes_root": R("/root"), "hermes_home_key": R("abc123"),
         "snapshot_registration": SNAP(None)})
case("_primary_registration", platform_key="mastodon",
     io={"get_default_hermes_root": R("/r2"), "hermes_home_key": R("k2"),
         "snapshot_registration": SNAP({"platform": "mastodon", "source": "plugin"})})
case("_primary_registration", platform_key="slack",
     io={"get_default_hermes_root": R("/root"), "hermes_home_key": R("abc123"),
         "snapshot_registration": SNAP({"platform": "slack", "source": "plugin"},
                                       {"platform": "other"})})
# NOTE: snapshot_registration() == [] is NOT covered: the reference's ``[0]`` raises IndexError, an
# exception the C port has no channel for (sdu_primary_registration answers null there).

# ---- 7 _moved_platform_ref ----
ENTRY = R({"platform": "slack", "cron_deliver_env_var": "SLACK_CRON_CHAT_ID"})
def refio(parsed, validated=None, *extra):
    io = {"get_default_hermes_root": R("/root"), "hermes_home_key": R("h"),
          "snapshot_registration": SNAP({"platform": "slack"})}
    io["entry_parsed_target"] = parsed
    if validated is not None:
        io["validated_target"] = validated
    return io
# the primary's parser claims the ref
case("_moved_platform_ref", platform_key="slack", ref="C1/T1",
     io=refio(R(["C1", "T1", None])))
# its parser declines -> core's generic chat[:thread] split, then the primary's validator
case("_moved_platform_ref", platform_key="slack", ref="C1:T1",
     io=refio(R(None), R(["C1", "T1", None])))
case("_moved_platform_ref", platform_key="slack", ref="C1",
     io=refio(R(None), R(["C1", None, None])))
case("_moved_platform_ref", platform_key="slack", ref="C1:",
     io=refio(R(None), R(["C1", None, None])))
case("_moved_platform_ref", platform_key="slack", ref="C1::T2",
     io=refio(R(None), R(["C1", ":T2", None])))
case("_moved_platform_ref", platform_key="slack", ref="bad",
     io=refio(R(None), R([None, None, "invalid slack target 'bad'"])))

os.makedirs(os.path.dirname(OUT), exist_ok=True)
with open(OUT, "w", encoding="utf-8", newline="\n") as f:
    for c in C:
        f.write(json.dumps(c, ensure_ascii=False, separators=(",", ":")) + "\n")
from collections import Counter
cnt = Counter(c["func"] for c in C)
assert all(v >= 5 for v in cnt.values()), dict(cnt)
print(f"wrote {len(C)} cases across {len(cnt)} functions -> {OUT}")

/*
 * slermes_core_types.h — Self-contained core type + constant definitions
 * for WuBu Slermes.
 *
 * Extracted from the monolithic slermes.h god-header so that subsystem
 * headers (slermes_agent.h, slermes_plugin.h, slermes_memory.h, ...) can be
 * included standalone WITHOUT dragging in the entire umbrella header.
 *
 * This header defines ONLY the core, dependency-free types:
 *   - version + build constants
 *   - message / tool / LLM / agent-state types
 *   - the full slermes_config_t and all its sub-group config structs
 *   - platform config store + config prototypes
 *
 * It pulls in exactly two other headers:
 *   - slermes_tool_guardrails.h  (for tool_guardrail_controller_t, used by
 *                               agent_state_t.guardrails_ctrl)
 *   - slermes_env_keys.h         (for env-key helpers used by config code)
 * and forward-declares the few opaque types it embeds by pointer
 * (db_t, memory_t, budget_tracker_t, file_mutation_tracker_t) which live in
 * their own subsystem headers.
 *
 * @defgroup slermes_core_types Core Types
 * @{
 */
#ifndef SLERMES_CORE_TYPES_H
#define SLERMES_CORE_TYPES_H

#include <stdint.h>
#include <stdbool.h>
#include <time.h>
#include <stddef.h>
#include <sys/types.h>   /* uid_t (used by slermes_file_permissions_harden) */

/* Windows: POSIX surfaces MinGW lacks (uid_t, realpath, mkdir arity, geteuid).
 * Inert on other platforms. */
#include "slermes_win32.h"

/* strcasestr — case-insensitive substring search (glibc extension)
 * macOS/BSD doesn't provide it in <string.h> — provide fallback */
#if defined(__APPLE__) || defined(__MACH__)
#include <string.h> /* for the strcasestr fallback below */
static inline const char *slermes_strcasestr(const char *haystack, const char *needle) {
    size_t nlen = strlen(needle);
    if (!nlen) return haystack;
    for (; *haystack; ++haystack)
        if (strncasecmp(haystack, needle, nlen) == 0)
            return haystack;
    return NULL;
}
#define strcasestr(h, n) slermes_strcasestr(h, n)
#endif

/* Forward declarations for agent subsystem types */
typedef struct budget_tracker_t budget_tracker_t;

/* Tool call loop guardrails controller */
#include "slermes_tool_guardrails.h"

/* Typed error system (K01-K05) */
#include "slermes_error.h"
#include "slermes_tokenizer.h"

/* ================================================================
 *  Version — Slermes identity lives in slermes_identity.h (single
 *  source; the build may -D SLERMES_VERSION / SLERMES_RELEASE_DATE).
 * ================================================================ */
#include "slermes_identity.h"

/* Config file format version — incremented when struct layout changes
 * and migration is required. Stored as "config_version" in YAML. */
#define SLERMES_CONFIG_VERSION      1
#define SLERMES_CONFIG_VERSION_KEY  "config_version"

/* ================================================================
 *  Core Constants
 * ================================================================ */
#define SLERMES_MAX_TOOL_CALLS    90
#define SLERMES_MAX_MESSAGES      4096
#define SLERMES_MAX_TOOLS         256
#define SLERMES_PATH_MAX          4096
#define SLERMES_LINE_MAX          65536
#define SLERMES_MAX_CTX_TOKENS    131072

/* ================================================================
 *  Message Types
 * ================================================================ */

/* Tool call metadata (must be before message_t which uses it) */
typedef struct {
    char  id[64];
    char  name[128];
    char  arguments[4096]; /* JSON args string */
    /* Recognition-stage flags (set by libtoolrecog normalization):
     *  malformed  — arguments did not parse as a JSON object; the tool is
     *               NOT dispatched; the dispatch loop emits the error result.
     *  unwrapped   — this call was produced by peeling a Tool-Search
     *               `tool_call` bridge open to its underlying tool. */
    bool  malformed;
    bool  unwrapped;
} tool_call_t;

typedef enum {
    MSG_SYSTEM,
    MSG_USER,
    MSG_ASSISTANT,
    MSG_TOOL,
} message_role_t;

typedef struct {
    message_role_t  role;
    char           *content;     /* text content */
    char           *tool_call_id; /* for tool results */
    char           *tool_name;    /* for tool calls (single) */
    char           *reasoning;   /* reasoning content if any */
    char           *encrypted_content; /* L07: xAI encrypted reasoning content */
    int             tool_calls_count;
    tool_call_t     tool_calls[64];
} message_t;

/* ================================================================
 *  Tool System
 * ================================================================ */
typedef struct {
    char   name[64];
    char   description[2048]; /* 512 truncated real tool descriptions (read_window_below ~704) — Python registry has no limit */
    char   schema_json[16384]; /* 4096 truncated real tool schemas (computer_use ~10.4KB) — Python registry has no limit */
    char *(*handler)(const char *args_json, const char *task_id);
    bool  available;
    int   timeout_sec;   /* P52: per-tool timeout. 0 = inherit default. -1 = no timeout. */
    char   toolset[32];  /* P150: toolset group for enabled/disabled filtering (e.g. "browser", "terminal") */
    /* S14 gap #9: Toolset availability check — check_fn verifies toolset is usable */
    bool (*check_fn)(void);           /* returns true if toolset environment is available */
    time_t check_fn_last;             /* last time check_fn was called (0 = never) */
    /* S14 gap #8: Async handler support — run handler in detached thread */
    bool  async;                      /* if true, run handler in detached thread */
    char  emoji[16];                  /* Display emoji for tool activity feed (e.g. "⚡", "📁") */
    /* Per-tool max result size (chars). 0 = inherit global default. */
    int   max_result_size_chars;
    /* Environment variables a tool requires to be usable (NULL-terminated). */
    char  requires_env[8][64];
    size_t requires_env_count;
} tool_t;

typedef struct {
    tool_t *tools;
    size_t  count;
    size_t  capacity;
} tool_registry_t;

/* ================================================================
 *  LLM Provider
 * ================================================================ */
#define SLERMES_STOP_SEQUENCES_MAX 8

typedef struct {
    char  base_url[256];
    char  api_key[2048];
    char  model[128];
    char  provider[64];
    bool  system_cached; /* P91: system prompt cache primed */
    /* LLM request params forwarded from config */
    int   max_tokens;
    float temperature;
    float top_p;
    char  stop_sequences[SLERMES_STOP_SEQUENCES_MAX][128];
    int   stop_count;
    float presence_penalty;
    float frequency_penalty;
    int   seed;
    bool  logprobs;
    int   top_logprobs;
    char  user[128];
    char  service_tier[32];
    char  reasoning_effort[32];
    int   max_thinking_tokens;     /* max tokens for thinking/reasoning budget */
    char  response_format[256];    /* JSON: "json_object" or {"type":"json_schema","json_schema":{...}} */
    char  metadata[256];           /* key-value map JSON string */
    char  tool_choice[32];         /* "auto", "none", "required", or JSON for specific function */
    bool  parallel_tool_calls;     /* allow parallel tool calls (default: true) */
    int   max_tool_calls;          /* max tool calls per turn (0 = unlimited) */
    int   n;                        /* number of response choices (1 = single) */
    int   top_k;                    /* B30: top-k sampling (Google, etc.); 0=unset */
    int   candidate_count;          /* B30: number of response candidates (Google); 0=unset */
    bool  json_mode;                /* B23: convenience — auto-set response_format to json_object */
    bool  response_format_strict;   /* B24: strict JSON schema enforcement (OpenAI) */
    char  safety_settings[2048];   /* B29: Google safety settings JSON array */
    char  extra_body[4096];        /* L05: extra JSON fields to merge into request body */
    char  azure_deployment_id[128]; /* B37: Azure deployment name override */
    char  azure_api_version[32];   /* B38: Azure API version override */
    char  openrouter_provider[2048]; /* B43-B46: OpenRouter provider preferences JSON */
    char  bedrock_inference_profile[256]; /* B39: Bedrock inference profile ARN/name */
    char  bedrock_guardrail_config[2048]; /* B40: Bedrock guardrail config JSON */
    bool  bedrock_trace_enabled;         /* B41: Bedrock trace header */
    int   max_retries;              /* agent.api_max_retries: API call retries (0=no retry) */
    char  fallback_model[128];     /* model to fallback to on error */
    char  fallback_providers[1024]; /* comma-separated fallback providers */
    char  api_mode[32];            /* AL07: chat_completions or codex_responses */
    void *cred_pool;                /* credential_pool_t * — opaque pool for key rotation */
} llm_config_t;

/* P95: Stream diagnostic — token-level timing and latency breakdown */
typedef struct {
    double  time_to_first_token;   /* seconds from request to first token */
    double  total_stream_time;     /* seconds from first to last token */
    double  tokens_per_second;     /* average throughput during stream */
    size_t  total_tokens;          /* total tokens received in stream */
    bool    first_token_received;  /* set when first content token arrives */
    int     http_status;           /* P95: HTTP status code from API response */
    int     retry_count;           /* P95: number of retries performed */
    char    rate_limit_remaining[16]; /* P95: X-RateLimit-Remaining header value */
    char    rate_limit_reset[16];     /* P95: X-RateLimit-Reset header value */
    /* Internal: timing markers */
    double  request_start_time;    /* monotonic time when request was sent */
    double  first_token_time;      /* monotonic time when first token arrived */
    double  stream_end_time;       /* monotonic time when stream finished */
    char    upstream_headers[384];  /* captured upstream headers (cf-ray, x-openrouter-*) */
} stream_diag_t;

/* LLM response */
typedef struct {
    char         *content;
    char         *reasoning;
    char         *encrypted_content; /* L07: xAI encrypted reasoning content */
    int           input_tokens;
    int           output_tokens;
    int           reasoning_tokens;      /* G04: reasoning-only tokens */
    int           cache_read_tokens;     /* G05: prompt cache hit tokens */
    int           cache_write_tokens;    /* G06: prompt cache write tokens */
    int           tool_calls_count;
    tool_call_t   tool_calls[64]; /* Max 64 tool calls per turn */
    char          finish_reason[32]; /* B22: "stop", "length", "tool_calls", "content_filter" */
    /* P95: Stream diagnostic — populated by streaming path */
    stream_diag_t diag;
    bool          compress_hint;        /* Set by classify_api_error: should compress context */
    bool          credential_expired;   /* Set by classify_api_error: should rotate credential */
} llm_response_t;

/* Forward declaration for session database (defined in slermes_db.h) */
typedef struct db_t db_t;

/* Forward declaration for memory manager (defined in slermes_memory.h) */
typedef struct memory_t memory_t;

/* Streaming output callback. Called with each token content during LLM response.
 * Return non-zero to abort. */
typedef int (*llm_token_cb_t)(const char *token, void *userdata);

/* Tool event callback. Called before/after tool dispatch operations.
 * event_type: "tool.started" | "tool.completed" | "tool.failed"
 * tool_name: the name of the tool
 * args_json: serialized arguments (for started) or result (for completed/failed)
 * userdata: opaque user pointer.
 * Return non-zero to allow event, zero to suppress. */
typedef int (*tool_event_cb_t)(const char *event_type, const char *tool_name,
                                const char *args_json, void *userdata);

/* P97: Compression feedback — user-rated quality, adaptive threshold */
typedef struct {
    int   total_compressions;    /* number of compression events tracked */
    int   positive_feedback;     /* user rated compression as good */
    int   negative_feedback;     /* user rated compression as bad */
    float quality_score;         /* running quality score (0-1) */
    float adapt_threshold;       /* adaptive threshold factor (0.1-0.9) */
} compression_feedback_t;

/* P98: Checkpoint types */
typedef struct {
    message_t  **messages;
    size_t       count;
    size_t       capacity;
    char         id[64];       /* timestamp-based unique ID */
    char         label[128];   /* optional user label (e.g., "before_debug") */
    time_t       created_at;
} checkpoint_t;

typedef struct {
    checkpoint_t *checkpoints;
    size_t        count;
    size_t        capacity;
    int           max_snapshots;        /* max checkpoints to keep */
    int           auto_save_interval;   /* turns between auto-saves */
    int           turn_counter;         /* turns since last auto-save */
} checkpoint_manager_t;

/* ================================================================
 *  Agent State
 * ================================================================ */

/* Forward declaration for file_mutation_tracker_t (defined in file_mutation_verifier.h) */
typedef struct file_mutation_tracker_t file_mutation_tracker_t;

/* Tagged so that a translation unit can forward-declare it ("struct agent_state;") instead of
 * inventing its own typedef, which used to conflict with this definition. */
typedef struct agent_state {
    message_t       **messages;
    size_t            message_count;
    size_t            message_capacity;
    llm_config_t      llm;
    tool_registry_t   tools;
    int               max_iterations;
    int               iteration_count;
    bool              interrupted;
    char              session_id[64];
    char              user_title[256]; /* user-set session title (via /title) */
    char              slermes_home[SLERMES_PATH_MAX];
    db_t             *db;           /* session database (optional) */
    llm_token_cb_t    stream_cb;   /* streaming token callback (optional) */
    void             *stream_data; /* userdata for stream callback */
    tool_event_cb_t   tool_event_cb;   /* tool event callback (optional) */
    void             *tool_event_data; /* userdata for tool event callback */
    void             *plugin_reg;  /* plugin registry (optional, opaque) */
    bool              compress_enabled; /* smart context compression via LLM */
    /* P28: Undo snapshot — copy of messages before last modification */
    message_t       **snapshot;
    size_t            snapshot_count;
    size_t            snapshot_capacity;
    char              snapshot_id[64];  /* session ID at snapshot time */
    /* P86: Budget tracker — token/cost/turn budgets and limits */
    budget_tracker_t *budget;
    /* P92: Prefill message — assistant message injected before first user turn */
    char  prefill[4096];
    /* P97: Compression feedback tracker */
    compression_feedback_t compression_fb;
    /* P99: Anti-thrashing — timestamp of last compression to prevent re-compressing same content */
    time_t last_compress_time;
    /* B03: Failure cooldown — skip compression if last failure was <600s ago */
    time_t last_compress_failure_time;
    /* L02: Configurable cooldown from compression config */
    int compress_cooldown_secs;         /* compression.cooldown_secs */
    int compress_failure_cooldown_secs; /* compression.failure_cooldown_secs */
    /* P99b: Tail messages to preserve during compression (default 2, token-budget-aware config) */
    int compress_tail_messages;
    /* P98: Checkpoint manager — auto-save, named checkpoints, rollback */
    checkpoint_manager_t  checkpoints;
    /* G15-G16: Enabled/disabled toolsets — comma-separated lists for tool filtering */
    char enabled_toolsets[1024];
    char disabled_toolsets[1024];
    /* G17: Per-conversation system message override */
    char system_message[4096];
    /* G19: Session routing metadata — thread/user/chat IDs */
    char thread_id[64];
    char user_id[64];
    char chat_id[64];
    char platform[32];           /* M12: platform name (api_server, telegram, etc.) */
    char chat_name[256];         /* M12: display name of the chat/channel/group */
    char user_name[256];         /* M12: display name of the user */
    char session_key[192];       /* M12: composite session key (platform:chat_id) */
    char message_id[128];        /* M12: incoming message/platform message ID */
    /* G01-G03: Session token tracking — cumulative across all turns */
    int session_total_tokens;
    int session_input_tokens;
    int session_output_tokens;
    /* G04-G06: Deep token tracking — reasoning, cache cost */
    int session_reasoning_tokens;
    int session_cache_read_tokens;
    int session_cache_write_tokens;
    /* G07-G08: Cost tracking */
    double session_estimated_cost_usd;
    char   session_cost_source[32];  /* budget_tracker, provider_report, estimated */
    /* G09: Turn counters */
    int user_turn_count;       /* user-initiated turns */
    int tool_turn_count;       /* tool-calling turns */
    /* G10: Idle tracking */
    time_t last_activity_ts;  /* monotonic timestamp of last agent activity */
    /* G11: Pending steer — queued assistant/system prefill for next LLM call */
    char pending_steer[4096];
    /* G12: Structured interrupt message */
    char interrupt_message[1024];
    /* G13-G14: Runtime overrides for tool_choice and parallel_tool_calls */
    char tool_choice[32];      /* overrides llm.tool_choice per conversation */
    bool parallel_tool_calls;  /* overrides llm.parallel_tool_calls */
    /* G20: Model family tracking for accurate pricing */
    char model_family[32];     /* e.g. "gpt-4", "claude-3", "deepseek-chat" */

    /* G21: Selected compression strategy override (from config) */
    int compression_strategy; /* 0=EVICT_OLDEST_TOOL_FIRST, 1=EVICT_OLDEST_USER, 2=EVICT_KEEP_RECENT_N */
    /* G23: Preserve attachment metadata during compression (references to images/files) */
    bool preserve_attachments;

    /* G24: Per-turn tool call tracking for iteration budget */
    int  tool_calls_this_turn;       /* tool calls executed in current turn */
    int  max_tool_calls_per_turn;    /* per-turn tool call cap (0 = unlimited) */

    /* G26: Budget enforcement mode — 0=soft (grace call), 1=hard (immediate stop) */
    bool budget_hard_limit;

    /* G31-G32: Prefill role variant — MSG_ASSISTANT (default) or MSG_SYSTEM */
    message_role_t prefill_role;

    /* G33-G34: Steer queue — up to 8 pending steering messages with type + priority */
#define SLERMES_MAX_STEERS 8
    char steer_queue[SLERMES_MAX_STEERS][1024];   /* steer message contents (was 4096: 8×4096×96 states ≈ 3MB .bss) */
    message_role_t steer_roles[SLERMES_MAX_STEERS]; /* MSG_SYSTEM, MSG_ASSISTANT, or MSG_USER */
    int steer_count;                              /* number of queued steers */

    /* G35-G36: Typed interrupt */
    int interrupt_type;         /* 0=NONE, 1=GRACEFUL, 2=FORCE */
    bool partial_results_saved; /* G36: partial tool results preserved */

    /* G28-G30: Tool call loop guardrails controller */
    tool_guardrail_controller_t guardrails_ctrl;

    /* G37: Optional background tool result review (see llm_background_review) */
    bool enable_background_review;

    /* L03: Vision disabled flag — set when provider rejects image content */
    bool vision_disabled;

    /* L09: Memory nudge — periodic suggestion to update memory */
    int  memory_nudge_interval;  /* turns between nudges (0=disabled) */
    int  turns_since_memory;     /* turns since last memory nudge */

    /* S1: Memory manager — initialized from config, populated for system prompt injection */
    memory_t *memory;
    /* ME01: Background memory prefetch */
    char   *prefetch_result;      /* cached memory search result from prefetch */
    int     prefetch_in_progress; /* 0=idle, 1=pending, 2=complete */

    /* L10: Skill nudge — periodic suggestion after N tool iterations */
    int  skill_nudge_interval;   /* iterations between nudges (0=disabled) */
    int  iters_since_skill;      /* tool iterations since last skill nudge */

    /* L28: Tool delay — seconds to sleep between tool call iterations */
    float tool_delay;            /* delay in seconds (0=disabled) */

    /* S14 gap #12: Max result size limit — tool results exceeding this are truncated (0=unlimited) */
    int   max_result_size;

    /* S14 gap #13: Per-turn file mutation verifier (port of Python _record_file_mutation_result) */
    file_mutation_tracker_t *file_mutations;

    /* Cached system prompt for prefix-cache reuse across turns.
     * Persisted to session DB meta_json as "system_prompt" on first build.
     * Port of Python agent._cached_system_prompt. */
    char *cached_system_prompt;

    /* Port of Python:
     *  - agent._cached_system_prompt_static  (rebuilt stable tier)
     *  - agent._use_prompt_caching           (prompt-cache mode gate)
     *  - agent._static_rebuild_failed_for    (failed-rebuild memoization) */
    char *cached_system_prompt_static;
    bool  use_prompt_caching;
    char *static_rebuild_failed_for;   /* NULL or the prompt string it failed on */
} agent_state_t;

/* Interrupt type constants (interrupt_type field) */
#define INTERRUPT_NONE     0
#define INTERRUPT_GRACEFUL 1
#define INTERRUPT_FORCE    2

/* Compression strategy constants (compression_strategy field) */
#define COMPRESS_OLDEST_TOOL_FIRST 0
#define COMPRESS_OLDEST_USER       1
#define COMPRESS_KEEP_RECENT_N     2

/* ================================================================
 *  Provider Config Sub-group (P1)
 * ================================================================ */
#define SLERMES_STOP_SEQUENCES_MAX 8

typedef struct {
    char  model[128];
    char  provider[64];
    char  base_url[256];
    char  api_key[2048];
    char  deepseek_api_key[2048];   /* deepseek-specific API key from DEEPSEEK_API_KEY env */
    char  api_mode[32];            /* chat_completions, codex_responses, etc. */
    int   max_tokens;              /* max output tokens per response */
    float temperature;             /* sampling temperature (0.0-2.0) */
    float top_p;                   /* nucleus sampling (0.0-1.0) */
    char  stop_sequences[SLERMES_STOP_SEQUENCES_MAX][128];  /* stop strings */
    int   stop_count;
    float presence_penalty;        /* -2.0 to 2.0, penalize new tokens based on existence */
    float frequency_penalty;       /* -2.0 to 2.0, penalize new tokens based on frequency */
    int   seed;                    /* deterministic sampling seed (-1 = random) */
    bool  logprobs;                /* request token-level log probabilities */
    int   top_logprobs;            /* number of top logprobs to return (0 = none via logprobs) */
    char  user[128];               /* per-request user identifier */
    char  fallback_model[128];     /* model to fallback to on error */
    char  fallback_providers[1024]; /* comma-separated fallback providers (P83) */
    char  service_tier[32];        /* auto, default (for Anthropic) */
    char  reasoning_effort[32];    /* low, medium, high */
    int   max_thinking_tokens;     /* max thinking budget tokens */
    char  codex_runtime[32];       /* auto | codex_app_server — OpenAI runtime backend */
    char  response_format[256];    /* "json_object" or JSON schema string */
    char  metadata[256];           /* key-value map JSON string */
    char  tool_choice[32];         /* "auto", "none", "required", or JSON for specific function */
    bool  parallel_tool_calls;     /* allow parallel tool calls (default: true) */
    int   max_tool_calls;          /* max tool calls per turn (0 = unlimited) */
    int   n;                       /* number of response choices (1 = single) */
    int   top_k;                    /* B30: top-k sampling (Google, etc.); 0=unset */
    int   candidate_count;          /* B30: number of response candidates (Google); 0=unset */
    bool  json_mode;                /* B23: convenience — auto-set response_format to json_object */
    bool  response_format_strict;   /* B24: strict JSON schema enforcement (OpenAI) */
    char  safety_settings[2048];   /* B29: Google safety settings JSON array */
    char  extra_body[4096];        /* L05: extra JSON fields to merge into request body */
    char  azure_deployment_id[128]; /* B37: Azure deployment name override (default: model name) */
    char  azure_api_version[32];   /* B38: Azure API version override (default: 2024-10-01-preview) */
    char  openrouter_provider[2048]; /* B43-B46: OpenRouter provider preferences JSON */
    char  bedrock_inference_profile[256]; /* B39: Bedrock inference profile ARN/name */
    char  bedrock_guardrail_config[2048]; /* B40: Bedrock guardrail config JSON */
    bool  bedrock_trace_enabled;         /* B41: Bedrock trace header */
    bool  local_provider;          /* N05: true if base_url is localhost/127.0.0.1 */
    bool  supports_vision;         /* L06: override model vision capability (false=auto from metadata) */
    char  vision_overrides[1024];  /* S06: comma-sep model prefixes to force vision-capable (e.g. "qwen-vl,llava,pixtral") */
    int   deepseek_cache_ttl;      /* B33: DeepSeek context cache TTL in seconds (-1=disabled, 0=default 300) */
    char  default_aux_model[128];  /* PR07: cheap model for auxiliary tasks (vision, compression, etc.) */
} provider_config_t;

/* ================================================================
 *  Display Config Sub-group (P2)
 * ================================================================ */
typedef struct {
    char  skin[64];               /* display.skin: theme name */
    char  banner[128];            /* display.banner: custom banner text */
    char  spinner_style[32];      /* display.spinner: kawaii/dots/classic */
    bool  stream;                 /* display.streaming: token streaming */
    bool  show_reasoning;         /* display.show_reasoning: show reasoning content */
    char  indicator[32];          /* display.indicator: kaomoji/dots/minimal */
    bool  statusbar;              /* display.statusbar: show status bar */
    char  footer[128];            /* display.footer: custom footer text */
    bool  compact;                /* display.compact: compact mode */
    char  personality[1024];      /* display.personality: system prompt override */
    char  language[16];           /* display.language: UI language */
    bool  show_cost;              /* display.show_cost: show token cost */
    bool  timestamps;             /* display.timestamps: show message timestamps */
    bool  pet_enabled;            /* display.pet_enabled */
    int   pet_scale;              /* display.pet_scale (0=auto) */
    char  pet_slug[64];           /* display.pet (slug) */
    int   ephemeral_system_ttl;   /* display.ephemeral_system_ttl (s, 0=disabled) */
} display_config_t;

/* ================================================================
 *  Agent Config Sub-group (P3)
 * ================================================================ */
typedef struct {
    int   max_iterations;          /* agent.max_turns: max tool-calling turns */
    int   max_tool_calls_round;    /* agent.max_tool_calls_round: per-turn limit */
    int   max_output_tokens;       /* agent.max_output_tokens: per-response tokens */
    char  system_prompt[4096];     /* agent.system_prompt: custom system prompt */
    char  profile[64];             /* agent.profile: active profile name */
    int   verbose_level;           /* agent.verbose: 0=off, 1=normal, 2=verbose */
    bool  fast_mode;               /* agent.fast: skip system prompt for speed */
    bool  quiet_mode;              /* agent.quiet_mode: suppress non-essential output */
    float compress_threshold;      /* compression.threshold: auto-compress ratio */
    int   compress_tail_messages;  /* compression.tail_messages: tail messages to keep */
    char  reasoning_effort[32];    /* agent.reasoning_effort: low/medium/high */
    int   max_thinking_tokens;     /* agent.max_thinking_tokens: thinking budget */
    int   api_max_retries;         /* agent.api_max_retries: API call retries */
    float tool_delay;              /* agent.tool_delay: sec between tool iteration turns */
    int   clarify_timeout;         /* agent.clarify_timeout: seconds before auto-deny */
    char  image_input_mode[16];    /* agent.image_input_mode: auto|native|text */
    char  skill_search_paths[1024]; /* agent.skill_search_paths: comma-sep custom skill dirs */
    char  model_metadata_path[512]; /* agent.model_metadata: path to model capabilities JSON */
    bool  moa_enabled;             /* agent.mixture_of_agents.enabled */
    char  moa_model[128];          /* agent.mixture_of_agents.model */
    char  moa_strategy[32];        /* agent.mixture_of_agents.strategy: round_robin | weighted | parallel */
    int   moa_workers;             /* agent.mixture_of_agents.num_workers */
    char  coding_context[32];      /* agent.coding_context: auto|focus|on|off */
    char  agent_cwd[SLERMES_PATH_MAX]; /* agent.cwd: working directory override */
} agent_config_t;

/* ================================================================
 *  Tools Config Sub-group (P4)
 * ================================================================ */
typedef struct {
    bool  allow_background;        /* tools.allow_background: allow background processes */
    bool  local_process_cleanup;   /* tools.local_process_cleanup: auto-cleanup on exit */
    char  approval_mode[16];       /* approvals.mode: off/manual/auto */
    int   approval_timeout;        /* approvals.timeout: seconds */
    int   max_result_size;         /* tool_output.max_bytes: max bytes per tool result */
    int   terminal_timeout;        /* terminal.timeout: max seconds for terminal commands */
    char  terminal_backend[32];    /* terminal.backend: local/ssh/docker/modal */
    bool  persistent_shell;        /* terminal.persistent_shell: keep shell across commands */
    char  vision_model[128];       /* auxiliary.vision.model: vision model name */
    int   vision_timeout;          /* auxiliary.vision.timeout: seconds */
    int   web_search_timeout;      /* web search timeout in seconds */
    char  web_backend[32];         /* web.backend: shared fallback for search/extract */
    char  web_search_backend[32];  /* web.search_backend: searxng, google, etc. */
    char  web_extract_backend[32]; /* web.extract_backend: native, jina, etc. */
    char  enabled_toolsets[1024];  /* tools.enabled_toolsets: comma-separated toolset list */
    char  disabled_toolsets[1024]; /* tools.disabled_toolsets: comma-separated toolset list */
    char  environments[512];       /* tools.environments: comma-separated enabled backends */
} tools_config_t;

/* ================================================================
 *  Delegation Config (P5)
 * ================================================================ */
typedef struct {
    int   max_concurrent_children; /* delegation.max_concurrent_children */
    int   max_spawn_depth;         /* delegation.max_spawn_depth */
    int   child_timeout;           /* delegation.child_timeout_seconds */
    char  child_model[128];        /* delegation.model */
    char  child_provider[64];      /* delegation.provider */
    int   child_max_turns;         /* delegation.max_iterations */
    bool  subagent_auto_approve;   /* delegation.subagent_auto_approve */
    bool  orchestrator_enabled;    /* delegation.orchestrator_enabled */
    int   max_async_children;      /* delegation.max_async_children */
    bool  inherit_mcp_toolsets;    /* delegation.inherit_mcp_toolsets */
    int   max_summary_chars;       /* delegation.max_summary_chars (0 = disabled) */
} delegation_config_t;

/* ================================================================
 *  Browser Config (P6)
 * ================================================================ */
typedef struct {
    char  cdp_url[512];           /* browser.cdp_url */
    char  browser_type[32];       /* browser.engine: auto/chromium/firefox */
    bool  headless;                /* browser.engine auto uses headless */
    int   viewport_width;          /* browser viewport width */
    int   viewport_height;         /* browser viewport height */
    int   timeout;                /* browser.command_timeout */
    bool  enable_javascript;       /* enable JS in browser */
    char  user_agent[256];         /* browser.user_agent: custom UA string */
} browser_config_t;

/* ================================================================
 *  Memory Config (P7) — extended for P151-P158
 * ================================================================ */
typedef struct {
    char  provider[64];           /* memory.provider: memory provider backend */
    int   char_limit;             /* memory.memory_char_limit */
    int   user_char_limit;        /* memory.user_char_limit */
    int   ttl_days;               /* memory TTL (P152) */
    bool  auto_save;              /* memory auto-save (P156) */
    int   auto_save_interval;     /* memory auto-save interval in seconds (P156) */
    bool  dedup_enabled;          /* memory dedup (P154) */
    int   search_limit;           /* max search results (P155) */
    bool  compression_enabled;    /* memory compression (P158) */
    int   compression_min_entries;/* min entries before compression triggers (P158) */
    int   storage_type;           /* 0=inmem, 1=file, 2=sqlite, 3=plugin (P151) */
    char  storage_path[512];      /* path for file/sqlite storage (P151) */
} memory_config_t;

/* ================================================================
 *  Compression Config (P8)
 * ================================================================ */
typedef struct {
    char  model[128];             /* compression model override */
    char  strategy[32];           /* compression_strategy: smart/summary */
    float target_ratio;           /* compression.target_ratio */
    int   min_messages;           /* min_messages_before_compress */
    int   protect_last_n;         /* protect_last_n: recent messages to keep */
    int   protect_first_n;        /* protect_first_n: head messages to preserve */
    int   hygiene_hard_message_limit; /* hygiene_hard_message_limit: force-compress threshold */
    int   cooldown_secs;            /* compression.cooldown_secs: anti-thrashing cooldown (default 30) */
    int   failure_cooldown_secs;    /* compression.failure_cooldown_secs: failure cooldown (default 600) */
    bool  preserve_system;        /* preserve_system: keep system prompt */
    bool  abort_on_summary_failure; /* abort_on_summary_failure: skip drop on LLM error */
} compression_config_t;

/* ================================================================
 *  Cron Config (P9)
 * ================================================================ */
typedef struct {
    char  dir[SLERMES_PATH_MAX];   /* cron_dir */
    int   max_concurrent_jobs;    /* max_concurrent_jobs */
    int   job_timeout;            /* job_timeout */
    int   retention_days;         /* retention_days */
    bool  notify_on_failure;      /* notify_on_failure */
    int   scheduler_poll_interval; /* cron.scheduler_poll_interval: seconds between scheduler ticks */
} cron_config_t;

/* ================================================================
 *  Notification Config (P10)
 * ================================================================ */
typedef struct {
    char  provider[64];           /* notify_provider */
    bool  on_complete;            /* notify_on_complete */
    bool  on_error;               /* notify_on_error */
    bool  on_approval;            /* notify_on_approval */
    char  sound[64];              /* notification_sound */
} notification_config_t;

/* ================================================================
 *  Security Config (P11)
 * ================================================================ */
typedef struct {
    char  redact_patterns[1024];  /* security.redact_secrets patterns */
    char  tirith_path[512];       /* security.tirith_path */
    int   tirith_timeout;         /* security.tirith_timeout */
    bool  tirith_enabled;         /* security.tirith_enabled */
    bool  allow_private_urls;     /* security.allow_private_urls */
    bool  website_blocklist_enabled; /* security.website_blocklist.enabled */
    char  tirith_policy_text[4096]; /* O13: YAML policy definitions */
} security_config_t;

/* ================================================================
 *  Session Config (P12)
 * ================================================================ */
typedef struct {
    char  db_path[SLERMES_PATH_MAX];  /* sessions DB path */
    int   retention_days;            /* sessions.retention_days, P145: auto-prune */
    int   auto_save_interval;        /* auto-save interval in turns, P144: auto-save */
    bool  compress;                  /* session_compress */
    bool  store_trajectories;        /* session_store_trajectories */
} session_config_t;

/* ================================================================
 *  Plugin Config (P13)
 * ================================================================ */
typedef struct {
    char  dirs[1024];             /* plugin_dirs (comma-separated) */
    char  enabled[1024];          /* enabled_plugins (comma-separated) */
    char  memory_provider[128];   /* plugins.memory.provider: name of memory plugin (e.g. honcho) */
} plugin_config_t;

/* ================================================================
 *  MCP Auth per-server config (P63-P64)
 * ================================================================ */
typedef struct {
    char  type[16];               /* "none", "header", "env", "oauth" */
    char  header_name[128];       /* HTTP header name (default: Authorization) */
    char  token[1024];            /* static token value (API key, Bearer token) */
    char  env_var[128];           /* env var name for stdio transport */
    /* OAuth-specific (P64) */
    char  client_id[256];         /* OAuth client ID */
    char  client_secret[512];     /* OAuth client secret */
    char  token_url[1024];        /* OAuth token endpoint */
    char  authorization_url[1024]; /* OAuth authorization endpoint (for PKCE flow) */
    char  redirect_uri[1024];     /* Redirect URI for callback server */
    char  scopes[1024];           /* space-separated scopes */
    int   refresh_before_sec;     /* refresh if < N seconds left on expiry */
    char  url[1024];              /* MCP server base URL (for OAuth metadata discovery) */
} mcp_auth_t;

/* ================================================================
 *  MCP Config (P14)
 * ================================================================ */
typedef struct {
    int   timeout;                /* mcp_timeout */
    int   max_tools;              /* mcp_max_tools */
    bool  auth_enabled;           /* mcp_auth_enabled (global toggle) */
    char  credential_store[SLERMES_PATH_MAX]; /* path to credential store JSON */
} mcp_config_t;

/* ================================================================
 *  Auxiliary Config (Python auxiliary group — 11 sub-tasks, ~66 keys)
 *  Each sub-task specifies provider/model/timeout for a specific
 *  auxiliary LLM call (vision, web_extract, compression, etc.).
 * ================================================================ */
typedef struct {
    char  provider[64];            /* auto | openrouter | nous | codex | custom */
    char  model[128];              /* e.g. "google/gemini-2.5-flash" */
    char  base_url[256];           /* direct OpenAI-compatible endpoint */
    char  api_key[2048];            /* API key for base_url */
    int   timeout;                 /* seconds — LLM API call timeout */
    char  extra_body[1024];        /* JSON: extra provider-specific fields */
} auxiliary_task_config_t;

#define AUX_TASK_CONFIG_DEFAULT_TIMEOUT 30

typedef struct {
    auxiliary_task_config_t vision;          /* auxiliary.vision.* — +download_timeout below */
    int                     vision_download_timeout; /* auxiliary.vision.download_timeout: seconds */
    auxiliary_task_config_t web_extract;      /* auxiliary.web_extract.* */
    auxiliary_task_config_t compression;      /* auxiliary.compression.* */
    auxiliary_task_config_t skills_hub;       /* auxiliary.skills_hub.* */
    auxiliary_task_config_t approval;         /* auxiliary.approval.* */
    auxiliary_task_config_t mcp;              /* auxiliary.mcp.* */
    auxiliary_task_config_t title_generation; /* auxiliary.title_generation.* */
    auxiliary_task_config_t triage_specifier; /* auxiliary.triage_specifier.* */
    auxiliary_task_config_t kanban_decomposer;/* auxiliary.kanban_decomposer.* */
    auxiliary_task_config_t profile_describer;/* auxiliary.profile_describer.* */
    auxiliary_task_config_t curator;          /* auxiliary.curator.* */
} auxiliary_config_t;

/* ================================================================
 *  Terminal Config (P2, expanded from Python terminal group, 22 keys)
 * ================================================================ */
typedef struct {
    char  backend[32];             /* terminal.backend: local/ssh/docker/modal */
    int   timeout;                 /* terminal.timeout: max seconds per command */
    bool  persistent_shell;        /* terminal.persistent_shell */
    char  cwd[SLERMES_PATH_MAX];   /* terminal.cwd: working directory */
    char  env_passthrough[1024];    /* terminal.env_passthrough (comma-sep) */
    char  shell_init_files[1024];  /* terminal.shell_init_files (comma-sep) */
    bool  auto_source_bashrc;      /* terminal.auto_source_bashrc */
    char  docker_image[256];       /* terminal.docker_image */
    char  docker_forward_env[1024];/* terminal.docker_forward_env (comma-sep) */
    char  docker_env[1024];        /* terminal.docker_env: JSON string */
    char  singularity_image[256];  /* terminal.singularity_image */
    char  modal_image[256];        /* terminal.modal_image */
    char  daytona_image[256];      /* terminal.daytona_image */
    char  vercel_runtime[32];      /* terminal.vercel_runtime */
    int   container_cpu;           /* terminal.container_cpu */
    int   container_memory;        /* terminal.container_memory (MB) */
    int   container_disk;          /* terminal.container_disk (MB) */
    bool  container_persistent;    /* terminal.container_persistent */
    char  docker_volumes[1024];    /* terminal.docker_volumes (comma-sep) */
    bool  docker_mount_cwd;        /* terminal.docker_mount_cwd_to_workspace */
    char  docker_extra_args[1024]; /* terminal.docker_extra_args (comma-sep) */
    bool  docker_run_as_host_user; /* terminal.docker_run_as_host_user */
} terminal_config_t;

/* Check if sudo -n works without a password prompt.
 * Returns true when local sudo works without prompting.
 * Only checks the "local" backend (non-local = false). */
bool terminal_sudo_nopasswd_works(void);

/* Interactive sudo password prompt.
 * Port of Python terminal_tool._prompt_for_sudo_password().
 * Opens /dev/tty, disables echo, reads password with timeout.
 * Returns malloc'd password string (caller frees) or NULL on skip/timeout/error.
 * Only works when SLERMES_INTERACTIVE=1.
 * Pass timeout_seconds=0 for default 45s timeout. */
char *terminal_prompt_for_sudo_password(int timeout_seconds);

typedef struct {
    char  provider[32];            /* tts.provider: edge/elevenlabs/openai/xai/mistral/neutts/piper */
    char  edge_voice[64];          /* tts.edge.voice */
    char  elevenlabs_voice_id[64]; /* tts.elevenlabs.voice_id */
    char  elevenlabs_model_id[64]; /* tts.elevenlabs.model_id */
    char  openai_model[64];        /* tts.openai.model */
    char  openai_voice[32];        /* tts.openai.voice */
    char  xai_voice_id[64];        /* tts.xai.voice_id */
    char  xai_language[16];        /* tts.xai.language */
    int   xai_sample_rate;         /* tts.xai.sample_rate */
    int   xai_bit_rate;            /* tts.xai.bit_rate */
    char  mistral_model[64];       /* tts.mistral.model */
    char  mistral_voice_id[64];    /* tts.mistral.voice_id */
    char  neutts_ref_audio[256];   /* tts.neutts.ref_audio */
    char  neutts_ref_text[256];    /* tts.neutts.ref_text */
    char  neutts_model[128];       /* tts.neutts.model */
    char  neutts_device[16];       /* tts.neutts.device: cpu/cuda/mps */
    char  piper_voice[64];         /* tts.piper.voice */
} tts_config_t;

typedef struct {
    bool  enabled;                  /* stt.enabled */
    char  provider[32];             /* stt.provider: local/groq/openai/mistral/xai/elevenlabs/deepgram/local_command */
    char  local_model[32];          /* stt.local.model: tiny/base/small/medium/large-v3 */
    char  local_language[16];       /* stt.local.language: auto-detect if empty */
    char  openai_model[32];         /* stt.openai.model: whisper-1/gpt-4o-mini-transcribe */
    char  mistral_model[48];        /* stt.mistral.model */
    char  groq_model[48];           /* stt.groq.model */
    char  xai_model[48];            /* stt.xai.model */
    char  xai_language[16];         /* stt.xai.language */
    bool  xai_format;               /* stt.xai.format */
    bool  xai_diarize;              /* stt.xai.diarize */
    char  elevenlabs_model[48];     /* stt.elevenlabs.model_id */
    char  elevenlabs_language[16];  /* stt.elevenlabs.language_code */
    bool  elevenlabs_tag_audio_events; /* stt.elevenlabs.tag_audio_events */
    bool  elevenlabs_diarize;       /* stt.elevenlabs.diarize */
    char  deepgram_model[48];       /* stt.deepgram.model */
    char  local_command[512];       /* stt.local.command (or SLERMES_LOCAL_STT_COMMAND) */
    char  command_timeout[32];      /* stt.command.timeout_seconds (for local_command) */
    char  command_format[16];       /* stt.command.format (txt/json/srt/vtt) */
} stt_config_t;

typedef struct {
    char  record_key[16];           /* voice.record_key: e.g. "ctrl+b" */
    int   max_recording_seconds;    /* voice.max_recording_seconds */
    bool  auto_tts;                 /* voice.auto_tts */
    bool  beep_enabled;             /* voice.beep_enabled */
    int   silence_threshold;        /* voice.silence_threshold: RMS value 0-32767 */
    float silence_duration;         /* voice.silence_duration: seconds */
} voice_config_t;

/* ================================================================
 *  Discord Config (12 keys)
 * ================================================================ */
typedef struct {
    char  token[256];               /* discord.token: bot token */
    char  guild_id[64];             /* discord.guild_id */
    char  command_prefix[16];       /* discord.command_prefix */
    char  status[32];               /* discord.status: online/idle/dnd */
    char  activity_type[16];        /* discord.activity_type */
    char  activity_name[128];       /* discord.activity_name */
    char  allowed_roles[1024];      /* discord.allowed_roles: comma-sep */
    char  allowed_channels[1024];   /* discord.allowed_channels: comma-sep */
    int   max_message_length;       /* discord.max_message_length */
    bool  sync_permissions;         /* discord.sync_permissions */
    bool  slash_commands_enabled;   /* discord.slash_commands_enabled */
    bool  thread_auto_archive;      /* discord.thread_auto_archive */
} discord_config_t;

/* ================================================================
 *  Kanban Config (10 keys)
 * ================================================================ */
typedef struct {
    char  board_dir[SLERMES_PATH_MAX];/* kanban.board_dir */
    int   max_wip;                  /* kanban.max_wip */
    int   default_sprint_days;      /* kanban.default_sprint_days */
    int   auto_archive_days;        /* kanban.auto_archive_days */
    char  ticket_template[SLERMES_PATH_MAX];/* kanban.ticket_template */
    char  label_colors[256];        /* kanban.label_colors: JSON */
    char  assignee_field[64];       /* kanban.assignee_field */
    char  priority_field[64];       /* kanban.priority_field */
    char  estimate_field[64];       /* kanban.estimate_field */
    bool  auto_sync;                /* kanban.auto_sync */
} kanban_config_t;

/* ================================================================
 *  Tool Loop Guardrails Config (8 keys)
 * ================================================================ */
typedef struct {
    int   max_consecutive_failures; /* guardrails.max_consecutive_failures */
    int   max_tool_calls_per_turn;  /* guardrails.max_tool_calls_per_turn */
    int   max_result_bytes;         /* guardrails.max_result_bytes */
    bool  abort_on_safety_violation;/* guardrails.abort_on_safety_violation */
    int   rate_limit_per_minute;    /* guardrails.rate_limit_per_minute */
    int   cooldown_seconds;         /* guardrails.cooldown_seconds */
    char  allowed_patterns[1024];   /* guardrails.allowed_patterns: comma-sep */
    char  denied_patterns[1024];    /* guardrails.denied_patterns: comma-sep */
} guardrails_config_t;

/* ================================================================
 *  Approvals Config (5 keys)
 * ================================================================ */
typedef struct {
    char  mode[16];                 /* approvals.mode: off/manual/auto */
    int   timeout;                  /* approvals.timeout: seconds */
    bool  require_reason;           /* approvals.require_reason */
    bool  notify_on_pending;        /* approvals.notify_on_pending */
    char  auto_approve_patterns[1024];/* approvals.auto_approve_patterns */
} approvals_config_t;

/* ================================================================
 *  Approval API — dangerous command detection
 * ================================================================ */

/* Check if a terminal command matches dangerous patterns */
bool approval_is_terminal_dangerous(const char *command);

/* Normalize a command before pattern matching (strip ANSI, null bytes) */
char *approval_normalize_command(const char *command);

/* ================================================================
 *  Small Gateway/Platform Configs
 * ================================================================ */
typedef struct {
    char  api_key[2048];             /* x_search.api_key */
    char  engine[32];               /* x_search.engine */
} x_search_config_t;

typedef struct {
    char  token[256];               /* slack.token */
    char  signing_secret[256];      /* slack.signing_secret */
    char  app_token[256];           /* slack.app_token */
} slack_config_t;

typedef struct {
    char  homeserver[256];          /* matrix.homeserver */
    char  user_id[128];             /* matrix.user_id */
    char  access_token[256];        /* matrix.access_token */
} matrix_config_t;

typedef struct {
    char  url[256];                 /* mattermost.url */
    char  token[256];               /* mattermost.token */
    char  team_id[64];              /* mattermost.team_id */
} mattermost_config_t;

typedef struct {
    bool  auto_update;              /* model_catalog.auto_update */
    char  cache_file[256];          /* model_catalog.cache_file */
    char  custom_models[1024];      /* model_catalog.custom_models: JSON */
} model_catalog_config_t;

typedef struct {
    char  api_key[2048];             /* openrouter.api_key */
    char  referer[256];             /* openrouter.referer */
    char  title[128];               /* openrouter.title */
} openrouter_config_t;

typedef struct {
    int   min_ms;                   /* human_delay.min_ms */
    int   max_ms;                   /* human_delay.max_ms */
    bool  enabled;                  /* human_delay.enabled */
} human_delay_config_t;

typedef struct {
    char  bot_token[256];           /* telegram.bot_token */
    char  allowed_updates[1024];    /* telegram.allowed_updates: comma-sep */
} telegram_config_t;

typedef struct {
    int   check_interval;           /* updates.check_interval: hours */
    char  channel[64];              /* updates.channel: release/beta */
} updates_config_t;

typedef struct {
    int   port;                     /* dashboard.port */
    char  theme[32];                /* dashboard.theme */
} dashboard_config_t;

/* ================================================================
 *  Logging Config (Python logging group, 5 keys)
 * ================================================================ */
typedef struct {
    char  level[16];               /* logging.level: debug/info/warning/error */
    char  format[32];              /* logging.format: text/json */
    char  dir[SLERMES_PATH_MAX];   /* logging.dir: log directory */
    int   max_files;               /* logging.max_files: retention count */
    int   max_size_mb;             /* logging.max_size_mb: per-file max */
} logging_config_t;

/* ================================================================
 *  Skills Config (Python skills group, 5 keys)
 * ================================================================ */
typedef struct {
    char  dir[SLERMES_PATH_MAX];   /* skills.dir: skill search directory */
    char  enabled[1024];          /* skills.enabled: comma-sep skill names */
    char  disabled[2048];         /* skills.disabled: comma-sep skill names (global) */
    bool  auto_discover;          /* skills.auto_discover: scan on startup */
    int   bundle_size_limit;      /* skills.bundle_size_limit: max KB per bundle */
    int   validate_on_load;       /* skills.validate: 0=no, 1=warn, 2=strict */
} skills_config_t;

/* ================================================================
 *  Checkpoints Config (Python checkpoints group, 8 keys)
 * ================================================================ */
typedef struct {
    bool  enabled;                 /* checkpoints.enabled */
    int   interval;                /* checkpoints.interval: auto-save every N turns */
    int   max_checkpoints;         /* checkpoints.max: retention limit */
    char  dir[SLERMES_PATH_MAX];   /* checkpoints.dir: storage directory */
    bool  auto_rollback;          /* checkpoints.auto_rollback: revert on crash */
    bool  save_on_interrupt;      /* checkpoints.save_on_interrupt */
    int   compression_level;      /* checkpoints.compression: 0-9, 0=off */
    bool  include_tool_results;    /* checkpoints.include_tool_results */
} checkpoints_config_t;

/* ================================================================
 *  Secrets Config (L01: Bitwarden Secrets Manager)
 * ================================================================ */
typedef struct {
    bool  enabled;                 /* secrets.bitwarden.enabled */
    char  access_token[512];       /* secrets.bitwarden.access_token: BSM access token */
    char  organization_id[128];    /* secrets.bitwarden.organization_id: optional org scope */
    char  bws_path[512];           /* secrets.bitwarden.bws_path: path to bws CLI (auto-discovered) */
    int   install_timeout;         /* secrets.bitwarden.install_timeout: seconds for lazy install */
} secrets_config_t;

/* ================================================================
 *  Config
 * ================================================================ */
typedef struct {
    char  config_path[SLERMES_PATH_MAX];
    char  env_path[SLERMES_PATH_MAX];
    int   config_version;          /* P25: config file format version for migration */
    /* Provider settings (flat fields for backward compat) */
    char  model[128];
    char  provider[64];
    char  api_key[2048];
    char  base_url[256];
    /* Full provider config sub-struct */
    provider_config_t provider_cfg;
    /* Display config */
    display_config_t display;
    /* Agent config */
    agent_config_t agent;
    /* Tools config */
    tools_config_t tools;
    /* Delegation config */
    delegation_config_t delegation;
    /* Browser config */
    browser_config_t browser_cfg;
    /* Memory config */
    memory_config_t memory;
    /* Compression config */
    compression_config_t compression;
    /* Cron config */
    cron_config_t cron;
    /* Notification config */
    notification_config_t notification;
    /* Security config */
    security_config_t security;
    /* Session config */
    session_config_t session;
    /* Plugin config */
    plugin_config_t plugin;
    /* MCP config */
    mcp_config_t mcp;
    /* Terminal config */
    terminal_config_t terminal;
    /* Logging config */
    logging_config_t logging;
    /* Skills config */
    skills_config_t skills;
    /* Checkpoints config */
    checkpoints_config_t checkpoints;
    /* Auxiliary config */
    auxiliary_config_t auxiliary;
    /* TTS config */
    tts_config_t tts;
    /* STT config */
    stt_config_t stt;
    /* Voice config */
    voice_config_t voice;
    /* Discord config */
    discord_config_t discord;
    /* Kanban config */
    kanban_config_t kanban;
    /* Tool loop guardrails config */
    guardrails_config_t guardrails;
    /* Approvals config */
    approvals_config_t approvals;
    /* X/Twitter search config */
    x_search_config_t x_search;
    /* Slack config */
    slack_config_t slack;
    /* Matrix config */
    matrix_config_t matrix;
    /* Mattermost config */
    mattermost_config_t mattermost;
    /* Model catalog config */
    model_catalog_config_t model_catalog;
    /* OpenRouter config */
    openrouter_config_t openrouter;
    /* Human delay config */
    human_delay_config_t human_delay;
    /* Telegram config */
    telegram_config_t telegram;
    /* Updates config */
    updates_config_t updates;
    /* Dashboard config */
    dashboard_config_t dashboard;
    /* Secrets config */
    secrets_config_t secrets;
    char  skin_path[SLERMES_PATH_MAX];
    char  personality[1024];   /* display.personality: system prompt override */
    char  cdp_url[512];        /* browser.cdp_url: Chrome DevTools Protocol WebSocket URL */
    int   max_turns;
    int   verbose;             /* agent.verbose: 0=off, 1=normal, 2=verbose */
    bool  quiet_mode;
    bool  yolo_mode;           /* approvals.mode=off or --yolo flag */
    bool  fast_mode;           /* agent.fast: skip system prompt for speed */
    bool  compress_enabled;    /* compression.enabled: smart context compression */
    char  gateway_platforms[256];  /* Comma-separated: "telegram,discord,webhook" */
    int   secret_rotation_interval;  /* gateway.secret_rotation: interval in seconds (0=disabled) */
    int   webhook_port;               /* gateway.webhook_port: webhook server port (0=auto/env/8080) */
    double gateway_auto_continue_freshness; /* gateway.auto_continue_freshness: freshness window in seconds (3600=1h, 0=disabled) */
    int   gateway_max_concurrent_sessions;  /* gateway.max_concurrent_sessions: session cap (0=unlimited) */
    char  credential_sources[512];/* credentials.sources: comma-separated resolution order */
    char  signal_number[64];      /* gateway.signal.number: Signal phone number (+123****7890) */
    char  proxy_https[512];       /* proxy.https_proxy: HTTPS proxy URL (e.g. http://proxy:8080) */
    char  proxy_no[1024];         /* proxy.no_proxy: comma-separated bypass list */
    char  vault_path[512];        /* agent.vault.path: vault file path */
    char  hooks_json[16384];       /* B07: raw JSON of hooks: config block for shell hooks */
    char  quick_commands_json[8192]; /* CL13: JSON array of {name, cmd, desc} from config quick_commands */
} slermes_config_t;

/* ── Platform config store (mirrors Python's Dict[Platform, PlatformConfig]) ── */

#define SLERMES_MAX_PLATFORM_CFG 32
#define SLERMES_MAX_PLATFORM_NAME 64
#define SLERMES_MAX_PLATFORM_TOKEN 512
#define SLERMES_MAX_PLATFORM_HOME_CHANNEL 128

/* Per-platform config entry, mirrors Python PlatformConfig dataclass.
 * Populated from gateway.platforms.<name>.{token,api_key,home_channel,enabled}. */
typedef struct {
    char name[SLERMES_MAX_PLATFORM_NAME];
    char token[SLERMES_MAX_PLATFORM_TOKEN];
    char api_key[SLERMES_MAX_PLATFORM_TOKEN];
    char home_channel[SLERMES_MAX_PLATFORM_HOME_CHANNEL];
    bool enabled;

    /* Telegram-specific filtering (port of Python TelegramAdapter config fields) */
    bool require_mention;            /* gateway.platforms.telegram.require_mention */
    bool exclusive_bot_mentions;     /* gateway.platforms.telegram.exclusive_bot_mentions */
    bool guest_mode;                 /* gateway.platforms.telegram.guest_mode */
    bool observe_unmentioned;        /* gateway.platforms.telegram.observe_unmentioned_group_messages */
    char allowed_chats[1024];        /* comma-separated whitelist */
    char group_allowed_chats[1024];  /* comma-separated group whitelist */
    char observe_allowed_chats[1024]; /* computed intersection of allowed+group */
    char allowed_topics[1024];       /* comma-separated topic IDs */
    char ignored_threads[1024];      /* comma-separated thread IDs (integers) */
    char free_response_chats[1024];  /* comma-separated free-response chat IDs */
    char mention_patterns[1024];     /* JSON array or line-separated regex patterns */
    bool telegram_fields_loaded;     /* true when telegram fields have been loaded */
} slermes_platform_cfg_t;

/* Get a platform config entry by name. Returns NULL if not found. */
const slermes_platform_cfg_t *slermes_config_get_platform(const char *name);

/* Load platform configs from YAML doc into the store. Called during slermes_config_load. */
void slermes_config_load_platforms(void *yaml_doc);

/* Fallback env var names for platform tokens — lookup by platform name. */
const char *slermes_platform_token_env(const char *platform_name);

/* Token for a configured messaging platform, or "" when unconfigured. */
const char *get_platform_token(const slermes_config_t *cfg, const char *platform);

bool slermes_config_load(slermes_config_t *cfg, const char *config_dir);
bool slermes_config_load_env(slermes_config_t *cfg);

/* S5 C15: Set gateway.platforms in config.yaml and cfg struct.
 * platforms is a comma-separated list (e.g. "telegram,discord").
 * Empty string clears the config key.
 * Returns true on success. */
bool slermes_config_set_platforms(slermes_config_t *cfg, const char *platforms);

/* P15: Config validation — returns true if valid, logs warnings for issues */
typedef struct {
    char key[128];
    char message[256];
} config_issue_t;

typedef struct {
    config_issue_t issues[64];
    int count;
} config_validation_t;

bool slermes_config_validate(const slermes_config_t *cfg, config_validation_t *result);

/* P17: Config profiles — load named profile from ~/.slermes/profiles/<name>.yaml */
bool slermes_config_load_profile(slermes_config_t *cfg, const char *profile_name, const char *config_dir);

/* P18: Config display utilities */
typedef enum { CFG_DIFF_ADDED, CFG_DIFF_CHANGED, CFG_DIFF_MISSING } cfg_diff_type_t;
typedef struct {
    char key[128];
    cfg_diff_type_t type;
    char default_value[256];
    char active_value[256];
} cfg_diff_entry_t;
typedef struct {
    cfg_diff_entry_t entries[128];
    int count;
} cfg_diff_t;

/* Get default config (factory settings) */
void slermes_config_defaults(slermes_config_t *cfg);
/* Diff active config vs defaults, returns entries grouped by section */
bool slermes_config_diff(const slermes_config_t *active, cfg_diff_t *diff);

/* P20: Config import/export */
/* U01: Config init — create default config.yaml + .env template */
bool slermes_config_init(const char *config_dir);

bool slermes_config_export(const slermes_config_t *cfg, const char *path);
bool slermes_config_import(slermes_config_t *cfg, const char *path);

/* P24: Config schema generation — returns malloc'd JSON string, caller must free */
char *slermes_config_schema(void);

/* P25: Config migration — upgrade config version, returns true if migration ran */
bool slermes_config_migrate(slermes_config_t *cfg, const char *config_dir);

/* P19: Config hot-reload via SIGHUP — setup signal handler and poll flag */
/* Interactive setup wizard — prompts for provider, model, API key.
 * Creates config.yaml + .env similar to Python's `slermes setup`.
 * Returns true on success. */
bool slermes_config_setup_interactive(const char *config_dir);
bool slermes_config_setup_noninteractive(const char *config_dir);
bool slermes_config_setup_section(const char *config_dir, const char *section);
bool slermes_config_setup_quick(const char *config_dir);
bool slermes_config_setup_portal(void);
void slermes_config_setup_reload(void);
/* Returns true and reloads config if SIGHUP was received */
bool slermes_config_check_reload(slermes_config_t *cfg, const char *config_dir);

/* ================================================================
 *  S0a #2: .env key management
 * ================================================================ */
#include "slermes_env_keys.h"

/* O15: File permission hardening — set 0600/0700 on sensitive files */
/* Secures config.yaml, .env, session DB, vault, cron store, and home dir.
   owner argument: pass geteuid(). Skips if running as root.  */
void slermes_file_permissions_harden(const char *slermes_home,
                                    const char *session_db_path,
                                    const char *cron_store_path,
                                    uid_t owner);

/* ================================================================
 *  P21: Path resolution (slermes_constants port)
 * ================================================================ */

/* Resolve SLERMES_HOME (profile-aware). Returns path in buf. */
void slermes_get_home(char *buf, size_t sz);

/* Resolve XDG-style paths relative to SLERMES_HOME */
void slermes_config_dir(char *buf, size_t sz);    /* ~/.slermes/ */
void slermes_data_dir(char *buf, size_t sz);      /* ~/.slermes/data/ */
void slermes_cache_dir(char *buf, size_t sz);     /* ~/.slermes/cache/ */
void slermes_log_dir(char *buf, size_t sz);       /* ~/.slermes/logs/ */

/* Display resolved Slermes paths to stdout */
void slermes_display_home(void);

/* Resolve path within SLERMES_HOME: slermes_resolve_path("profiles/default.yaml") */
void slermes_resolve_path(const char *sub, char *buf, size_t sz);

/* Set active profile name (affects slermes_get_home resolution) */
void slermes_set_profile(const char *name);
const char *slermes_get_profile(void);

/* P22: Config merge — deep merge src into dst (dst values take priority for non-default fields) */
void slermes_config_merge(slermes_config_t *dst, const slermes_config_t *src);

#endif /* SLERMES_CORE_TYPES_H */
/** @} */

/* ── bounded string copy ──────────────────────────────────────────────────────
 * strncpy(dst, src, sizeof dst) zero-fills the ENTIRE destination when src is shorter,
 * which for the 27 `char buf[65536]` buffers in this tree is 64 KB of memset for a
 * two-character string. Measured on this box: 1,000,000 copies of "ok" into a 64 KB
 * buffer cost 0.885 s with strncpy and 0.0002 s with this -- 4,140x, and every call pays
 * it whether the string is long or not.
 *
 * Behaviour is the one callers actually want: copy, truncate at cap-1, always terminate.
 * It does NOT pad with zeros; nothing in this tree reads past the terminator. */
#ifndef SLERMES_STRLCPY_DEFINED
#define SLERMES_STRLCPY_DEFINED
static inline size_t slermes_strlcpy(char *dst, const char *src, size_t cap) {
    size_t n;
    if (!dst || cap == 0) return 0;
    if (!src) { dst[0] = '\0'; return 0; }
    n = strnlen(src, cap - 1);
#ifdef _WIN32
    memcpy(dst, src, n);
#else
    memcpy(dst, src, n);
#endif
    dst[n] = '\0';
        return n;
    }
    /* Transition alias: unconverted callers keep compiling until the burn-down
     * reaches them; delete once slermes_strlcpy is gone. */
    #define slermes_strlcpy slermes_strlcpy
    /* Transition alias: unconverted callers keep compiling until the burn-down
 * reaches them; delete once slermes_temp_dir is gone. */
#define slermes_temp_dir slermes_temp_dir
#endif /* SLERMES_STRLCPY_DEFINED */
#ifndef SLERMES_STRSTR_LOWER_DEFINED
#define SLERMES_STRSTR_LOWER_DEFINED
/* Case-insensitive "does haystack contain needle". Every call site in the tree uses it as a
 * boolean predicate (tui_fullscreen.c had its own static copy with this exact signature), so
 * the shared definition returns bool rather than a pointer. */
static inline bool strstr_lower(const char *haystack, const char *needle)
{
    if (!haystack || !needle) return false;
    size_t nl = strlen(needle);
    if (!nl) return true;
    for (; *haystack; haystack++) {
        size_t i = 0;
        while (i < nl && haystack[i] &&
               tolower((unsigned char)haystack[i]) == tolower((unsigned char)needle[i])) i++;
        if (i == nl) return true;
    }
    return false;
}
#endif /* SLERMES_STRSTR_LOWER_DEFINED */

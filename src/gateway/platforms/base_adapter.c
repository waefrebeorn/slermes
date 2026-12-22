/*
 * gateway/platforms/base_adapter.c — BasePlatformAdapter implementation.
 *
 * Port of Python gateway/platforms/base.py BasePlatformAdapter class.
 *
 * Ports of Python (see per-function annotations):
 *   BasePlatformAdapter.__init__         -> gw_base_platform_adapter_new
 *   BasePlatformAdapter.connect          -> gw_base_platform_adapter_default_connect
 *   BasePlatformAdapter.disconnect       -> gw_base_platform_adapter_default_disconnect
 *   BasePlatformAdapter.send             -> gw_base_platform_adapter_default_send
 *   BasePlatformAdapter.edit_message     -> gw_base_platform_adapter_default_edit_message
 *   BasePlatformAdapter.delete_message   -> gw_base_platform_adapter_default_delete_message
 *   BasePlatformAdapter.send_image       -> gw_base_platform_adapter_default_send_image
 *   BasePlatformAdapter.send_animation   -> gw_base_platform_adapter_default_send_animation
 *   BasePlatformAdapter.send_voice       -> gw_base_platform_adapter_default_send_voice
 *   BasePlatformAdapter.send_video       -> gw_base_platform_adapter_default_send_video
 *   BasePlatformAdapter.send_document    -> gw_base_platform_adapter_default_send_document
 *   BasePlatformAdapter.send_image_file  -> gw_base_platform_adapter_default_send_image_file
 *   BasePlatformAdapter.send_typing      -> gw_base_platform_adapter_default_send_typing
 *   BasePlatformAdapter.stop_typing      -> gw_base_platform_adapter_default_stop_typing
 *   BasePlatformAdapter.send_slash_confirm -> gw_base_platform_adapter_default_send_slash_confirm
 *   BasePlatformAdapter.send_clarify     -> gw_base_platform_adapter_default_send_clarify
 *   BasePlatformAdapter.get_chat_info    -> gw_base_platform_adapter_default_get_chat_info
 *   BasePlatformAdapter.format_message   -> gw_base_platform_adapter_default_format_message
 *   BasePlatformAdapter._mark_connected  -> gw_base_platform_adapter_mark_connected
 *   BasePlatformAdapter._mark_disconnected -> gw_base_platform_adapter_mark_disconnected
 *   BasePlatformAdapter._set_fatal_error -> gw_base_platform_adapter_set_fatal_error
 *   BasePlatformAdapter._acquire_platform_lock -> gw_base_platform_adapter_acquire_lock
 *   BasePlatformAdapter._release_platform_lock -> gw_base_platform_adapter_release_lock
 *   BasePlatformAdapter.should_send_media_as_audio -> gw_should_send_media_as_audio
 *   BasePlatformAdapter.prepare_tts_text -> gw_prepare_tts_text
 *   BasePlatformAdapter.play_tts         -> gw_play_tts
 *   BasePlatformAdapter.build_source     -> gw_build_source
 *   BasePlatformAdapter.truncate_message -> gw_platform_truncate_message
 *   BasePlatformAdapter._is_retryable_error -> (static helper, not directly ported)
 *   BasePlatformAdapter._is_timeout_error -> (static helper, not directly ported)
 *   BasePlatformAdapter._merge_caption   -> gw_merge_caption
 *   BasePlatformAdapter._get_human_delay -> gw_get_human_delay
 *   BasePlatformAdapter._reply_anchor_for_event -> gw_reply_anchor_for_event
 *   BasePlatformAdapter._thread_metadata_for_source -> gw_thread_metadata_for_source
 */

#include "slermes_gateway_core.h"
#include "base.h"
#include "slermes_json.h"
#include "slermes_http.h"
#include "slermes_logger.h"
#include <string.h>
#include <stdlib.h>
#include <stdbool.h>
#include <stdio.h>
#include <time.h>
#include <pthread.h>

/* ================================================================
 *  Session tracker (opaque struct for session management)
 * ================================================================ */

typedef struct gw_session_state {
    char *session_key;
    pthread_mutex_t guard_mutex;
    bool guard_active;
    pthread_t owner_thread;
    void *pending_event;  // Opaque
    struct gw_session_state *next;
} gw_session_state_t;

typedef struct gw_session_tracker {
    gw_session_state_t *sessions;
    pthread_mutex_t mutex;
} gw_session_tracker_t;

static gw_session_tracker_t *gw_session_tracker_new(void) {
    gw_session_tracker_t *tracker = malloc(sizeof(gw_session_tracker_t));
    if (!tracker) return NULL;
    tracker->sessions = NULL;
    pthread_mutex_init(&tracker->mutex, NULL);
    return tracker;
}

static void gw_session_tracker_free(gw_session_tracker_t *tracker) {
    if (!tracker) return;
    gw_session_state_t *curr = tracker->sessions;
    while (curr) {
        gw_session_state_t *next = curr->next;
        free(curr->session_key);
        pthread_mutex_destroy(&curr->guard_mutex);
        free(curr);
        curr = next;
    }
    pthread_mutex_destroy(&tracker->mutex);
    free(tracker);
}

static gw_session_state_t *gw_session_tracker_get(gw_session_tracker_t *tracker, const char *session_key) {
    if (!tracker || !session_key) return NULL;
    pthread_mutex_lock(&tracker->mutex);
    gw_session_state_t *curr = tracker->sessions;
    while (curr) {
        if (strcmp(curr->session_key, session_key) == 0) {
            pthread_mutex_unlock(&tracker->mutex);
            return curr;
        }
        curr = curr->next;
    }
    pthread_mutex_unlock(&tracker->mutex);
    return NULL;
}

static gw_session_state_t *gw_session_tracker_ensure(gw_session_tracker_t *tracker, const char *session_key) {
    if (!tracker || !session_key) return NULL;
    pthread_mutex_lock(&tracker->mutex);
    gw_session_state_t *curr = tracker->sessions;
    while (curr) {
        if (strcmp(curr->session_key, session_key) == 0) {
            pthread_mutex_unlock(&tracker->mutex);
            return curr;
        }
        curr = curr->next;
    }
    curr = malloc(sizeof(gw_session_state_t));
    if (curr) {
        curr->session_key = strdup(session_key);
        pthread_mutex_init(&curr->guard_mutex, NULL);
        curr->guard_active = false;
        curr->owner_thread = 0;
        curr->pending_event = NULL;
        curr->next = tracker->sessions;
        tracker->sessions = curr;
    }
    pthread_mutex_unlock(&tracker->mutex);
    return curr;
}

/* ================================================================
 *  BasePlatformAdapter implementation
 * ================================================================ */

/* Port of Python: __init__ */
/* Base adapter constructor */
gw_base_platform_adapter_t *gw_base_platform_adapter_new(gw_platform_config_t *config, gw_platform_t platform) {
    gw_base_platform_adapter_t *adapter = malloc(sizeof(gw_base_platform_adapter_t));
    if (!adapter) return NULL;

    adapter->config = config;
    adapter->platform = platform;

    /* Default vtable */
    adapter->connect = gw_base_platform_adapter_default_connect;
    adapter->disconnect = gw_base_platform_adapter_default_disconnect;
    adapter->send = gw_base_platform_adapter_default_send;
    adapter->edit_message = gw_base_platform_adapter_default_edit_message;
    adapter->delete_message = gw_base_platform_adapter_default_delete_message;
    adapter->send_image = gw_base_platform_adapter_default_send_image;
    adapter->send_animation = gw_base_platform_adapter_default_send_animation;
    adapter->send_voice = gw_base_platform_adapter_default_send_voice;
    adapter->send_video = gw_base_platform_adapter_default_send_video;
    adapter->send_document = gw_base_platform_adapter_default_send_document;
    adapter->send_image_file = gw_base_platform_adapter_default_send_image_file;
    adapter->send_typing = gw_base_platform_adapter_default_send_typing;
    adapter->stop_typing = gw_base_platform_adapter_default_stop_typing;
    adapter->send_slash_confirm = gw_base_platform_adapter_default_send_slash_confirm;
    adapter->send_clarify = gw_base_platform_adapter_default_send_clarify;
    adapter->get_chat_info = gw_base_platform_adapter_default_get_chat_info;
    adapter->format_message = gw_base_platform_adapter_default_format_message;

    /* Capabilities */
    adapter->supports_code_blocks = false;
    adapter->typed_command_prefix = "/";

    /* Runtime state */
    adapter->running = false;
    adapter->fatal_error_code = NULL;
    adapter->fatal_error_message = NULL;
    adapter->fatal_error_retryable = true;

    /* Session tracking */
    adapter->session_tracker = gw_session_tracker_new();

    /* Private data */
    adapter->private_data = NULL;

    return adapter;
}

void gw_base_platform_adapter_free(gw_base_platform_adapter_t *adapter) {
    if (!adapter) return;
    free(adapter->fatal_error_code);
    free(adapter->fatal_error_message);
    gw_session_tracker_free(adapter->session_tracker);
    free(adapter);
}

/* Default implementations */

/* Port of Python: connect */
bool gw_base_platform_adapter_default_connect(gw_base_platform_adapter_t *adapter) { /* Python default is also a no-op */ 
    (void)adapter;
    return false;  // Subclasses must override
}

/* Port of Python: disconnect */
void gw_base_platform_adapter_default_disconnect(gw_base_platform_adapter_t *adapter) {
    (void)adapter;
    // Subclasses must override
}

/* Port of Python: send */
gw_send_result_t gw_base_platform_adapter_default_send(gw_base_platform_adapter_t *adapter,
                                                        const char *chat_id, const char *content,
                                                        const char *reply_to, json_node_t *metadata) {
    (void)adapter; (void)chat_id; (void)content; (void)reply_to; (void)metadata;
    return gw_send_result_new(false, NULL, "Not supported", NULL, false);
}

/* Port of Python: edit_message */
gw_send_result_t gw_base_platform_adapter_default_edit_message(gw_base_platform_adapter_t *adapter,
                                                                const char *chat_id, const char *message_id,
                                                                const char *content, bool finalize) {
    (void)adapter; (void)chat_id; (void)message_id; (void)content; (void)finalize;
    return gw_send_result_new(false, NULL, "Not supported", NULL, false);
}

/* Port of Python: delete_message */
bool gw_base_platform_adapter_default_delete_message(gw_base_platform_adapter_t *adapter,
                                                      const char *chat_id, const char *message_id) { /* Python default is also a no-op */ 
    (void)adapter; (void)chat_id; (void)message_id;
    return false;
}

/* Port of Python: send_image */
gw_send_result_t gw_base_platform_adapter_default_send_image(gw_base_platform_adapter_t *adapter,
                                                              const char *chat_id, const char *image_url,
                                                              const char *caption, const char *reply_to,
                                                              json_node_t *metadata) {
    (void)adapter; (void)chat_id; (void)image_url; (void)caption; (void)reply_to; (void)metadata;
    return gw_base_platform_adapter_default_send(adapter, chat_id, caption ? caption : image_url, reply_to, metadata);
}

/* Port of Python: send_animation */
gw_send_result_t gw_base_platform_adapter_default_send_animation(gw_base_platform_adapter_t *adapter,
                                                                  const char *chat_id, const char *animation_url,
                                                                  const char *caption, const char *reply_to,
                                                                  json_node_t *metadata) {
    return gw_base_platform_adapter_default_send_image(adapter, chat_id, animation_url, caption, reply_to, metadata);
}

/* Port of Python: send_voice */
gw_send_result_t gw_base_platform_adapter_default_send_voice(gw_base_platform_adapter_t *adapter,
                                                              const char *chat_id, const char *audio_path,
                                                              const char *caption, const char *reply_to,
                                                              json_node_t *metadata) {
    char *text = malloc(strlen("🔊 Audio: ") + strlen(audio_path) + 1);
    sprintf(text, "🔊 Audio: %s", audio_path);
    gw_send_result_t result = gw_base_platform_adapter_default_send(adapter, chat_id, text, reply_to, metadata);
    free(text);
    return result;
}

/* Port of Python: send_video */
gw_send_result_t gw_base_platform_adapter_default_send_video(gw_base_platform_adapter_t *adapter,
                                                              const char *chat_id, const char *video_path,
                                                              const char *caption, const char *reply_to,
                                                              json_node_t *metadata) {
    char *text = malloc(strlen("🎬 Video: ") + strlen(video_path) + 1);
    sprintf(text, "🎬 Video: %s", video_path);
    gw_send_result_t result = gw_base_platform_adapter_default_send(adapter, chat_id, text, reply_to, metadata);
    free(text);
    return result;
}

/* Port of Python: send_document */
gw_send_result_t gw_base_platform_adapter_default_send_document(gw_base_platform_adapter_t *adapter,
                                                                 const char *chat_id, const char *file_path,
                                                                 const char *caption, const char *file_name,
                                                                 const char *reply_to, json_node_t *metadata) {
    (void)file_name;
    char *text = malloc(strlen("📎 File: ") + strlen(file_path) + 1);
    sprintf(text, "📎 File: %s", file_path);
    gw_send_result_t result = gw_base_platform_adapter_default_send(adapter, chat_id, text, reply_to, metadata);
    free(text);
    return result;
}

/* Port of Python: send_image_file */
gw_send_result_t gw_base_platform_adapter_default_send_image_file(gw_base_platform_adapter_t *adapter,
                                                                   const char *chat_id, const char *image_path,
                                                                   const char *caption, const char *reply_to,
                                                                   json_node_t *metadata) {
    char *text = malloc(strlen("🖼️ Image: ") + strlen(image_path) + 1);
    sprintf(text, "🖼️ Image: %s", image_path);
    gw_send_result_t result = gw_base_platform_adapter_default_send(adapter, chat_id, text, reply_to, metadata);
    free(text);
    return result;
}

/* Port of Python: send_typing */
void gw_base_platform_adapter_default_send_typing(gw_base_platform_adapter_t *adapter,
                                                   const char *chat_id, json_node_t *metadata) { /* Python default is also a no-op */ 
    (void)adapter; (void)chat_id; (void)metadata;
    // Optional - subclasses override if platform supports it
}

/* Port of Python: stop_typing */
void gw_base_platform_adapter_default_stop_typing(gw_base_platform_adapter_t *adapter, const char *chat_id) {
    (void)adapter; (void)chat_id;
    // Optional - subclasses override if platform supports it
}

/* Port of Python: send_slash_confirm */
gw_send_result_t gw_base_platform_adapter_default_send_slash_confirm(gw_base_platform_adapter_t *adapter,
                                                                      const char *chat_id, const char *title,
                                                                      const char *message, const char *session_key,
                                                                      const char *confirm_id, json_node_t *metadata) {
    (void)adapter; (void)chat_id; (void)title; (void)message; (void)session_key; (void)confirm_id; (void)metadata;
    return gw_send_result_new(false, NULL, "Not supported", NULL, false);
}

/* Port of Python: send_clarify */
gw_send_result_t gw_base_platform_adapter_default_send_clarify(gw_base_platform_adapter_t *adapter,
                                                                const char *chat_id, const char *question,
                                                                char **choices, size_t choices_count,
                                                                const char *clarify_id, const char *session_key,
                                                                json_node_t *metadata) {
    (void)adapter; (void)chat_id; (void)question; (void)choices; (void)choices_count;
    (void)clarify_id; (void)session_key; (void)metadata;
    
    /* Text fallback - build numbered list */
    char *text = malloc(1024);
    if (!text) return gw_send_result_new(false, NULL, "OOM", NULL, false);
    
    if (choices && choices_count > 0) {
        sprintf(text, "❓ %s\n\n", question);
        for (size_t i = 0; i < choices_count; i++) {
            strcat(text, "  ");
            char num[16];
            sprintf(num, "%zu. ", i + 1);
            strcat(text, num);
            strcat(text, choices[i]);
            strcat(text, "\n");
        }
        strcat(text, "\nReply with the number, the option text, or your own answer.");
    } else {
        sprintf(text, "❓ %s", question);
    }
    
    gw_send_result_t result = gw_base_platform_adapter_default_send(adapter, chat_id, text, NULL, metadata);
    free(text);
    return result;
}

/* Port of Python: get_chat_info */
json_node_t *gw_base_platform_adapter_default_get_chat_info(gw_base_platform_adapter_t *adapter,
                                                             const char *chat_id) { /* Python default is also a no-op */ 
    (void)adapter; (void)chat_id;
    return NULL;
}

/* Port of Python: format_message */
char *gw_base_platform_adapter_default_format_message(gw_base_platform_adapter_t *adapter,
                                                       const char *content) {
    (void)adapter;
    return content ? strdup(content) : strdup("");
}

/* Utility helpers */

/* Port of Python: _mark_connected */
void gw_base_platform_adapter_mark_connected(gw_base_platform_adapter_t *adapter) {
    if (!adapter) return;
    adapter->running = true;
    free(adapter->fatal_error_code);
    adapter->fatal_error_code = NULL;
    free(adapter->fatal_error_message);
    adapter->fatal_error_message = NULL;
    adapter->fatal_error_retryable = true;
    // Write runtime status
}

/* Port of Python: _mark_disconnected */
void gw_base_platform_adapter_mark_disconnected(gw_base_platform_adapter_t *adapter) {
    if (!adapter) return;
    adapter->running = false;
    if (adapter->fatal_error_message) return;  // Don't overwrite fatal error
    // Write runtime status
}

/* Port of Python: _set_fatal_error */
void gw_base_platform_adapter_set_fatal_error(gw_base_platform_adapter_t *adapter,
                                               const char *code, const char *message, bool retryable) {
    if (!adapter) return;
    adapter->running = false;
    free(adapter->fatal_error_code);
    adapter->fatal_error_code = code ? strdup(code) : NULL;
    free(adapter->fatal_error_message);
    adapter->fatal_error_message = message ? strdup(message) : NULL;
    adapter->fatal_error_retryable = retryable;
    // Write runtime status
}

/* Port of Python: _acquire_platform_lock */
/* Port of BasePlatformAdapter._acquire_platform_lock: acquire the machine-
 * scoped gateway lock for this adapter's identity via gateway/status.c. */
bool gw_base_platform_adapter_acquire_lock(gw_base_platform_adapter_t *adapter,
                                            const char *scope, const char *identity,
                                            const char *resource_desc)
{
    extern bool gwstatus_acquire_scoped_lock(const char *scope, const char *identity,
                                             const char *metadata_json,
                                             char **out_existing);
    if (!adapter || !scope || !identity) return false;
    adapter->platform_lock_scope = scope;
    adapter->platform_lock_identity = identity;
    char *existing = NULL;
    bool acquired = gwstatus_acquire_scoped_lock(scope, identity, NULL, &existing);
    free(existing);
    if (!acquired && resource_desc)
        slermes_log(LOG_ERROR, "platform_adapter",
                   "%s already in use — stop the other gateway first",
                   resource_desc);
    return acquired;
}

/* Port of Python: _release_platform_lock */
/* Port of BasePlatformAdapter._release_platform_lock. */
void gw_base_platform_adapter_release_lock(gw_base_platform_adapter_t *adapter)
{
    extern void gwstatus_release_scoped_lock(const char *scope, const char *identity);
    if (!adapter) return;
    if (!adapter->platform_lock_identity || !*adapter->platform_lock_identity)
        return;
    gwstatus_release_scoped_lock(adapter->platform_lock_scope,
                                 adapter->platform_lock_identity);
    adapter->platform_lock_identity = NULL;
    adapter->platform_lock_scope = NULL;
}

/* Port of Python: should_send_media_as_audio */
/* Static helpers (from Python BasePlatformAdapter) */

bool gw_should_send_media_as_audio(gw_platform_t platform, const char *ext, bool is_voice) {
    (void)platform; // Platform-specific logic can be added when adapters are fully ported
    if (!ext) return false;
    
    // _AUDIO_EXTS
    const char *audio_exts[] = {".ogg", ".opus", ".mp3", ".wav", ".m4a", ".flac"};
    bool is_audio = false;
    for (size_t i = 0; i < sizeof(audio_exts)/sizeof(audio_exts[0]); i++) {
        if (strcasecmp(ext, audio_exts[i]) == 0) {
            is_audio = true;
            break;
        }
    }
    if (!is_audio) return false;
    
    // For all platforms except Telegram behavior, treat all audio same
    // Telegram-specific logic can be added when platform adapters are fully ported
    return true;
}

/* Port of Python: prepare_tts_text */
char *gw_prepare_tts_text(const char *text) {
    if (!text) return strdup("");
    
    // Strip markdown formatting
    char *result = strdup(text);
    if (!result) return NULL;
    
    // Remove *, _, `, #, [, ], (, )
    char *p = result;
    char *q = result;
    while (*p) {
        if (*p != '*' && *p != '_' && *p != '`' && *p != '#' &&
            *p != '[' && *p != ']' && *p != '(' && *p != ')') {
            *q++ = *p;
        }
        p++;
    }
    *q = '\0';
    
    // Truncate to 4000 chars
    if (strlen(result) > 4000) {
        result[4000] = '\0';
    }
    
    return result;
}

/* Port of Python: play_tts */
gw_send_result_t gw_play_tts(gw_base_platform_adapter_t *adapter,
                              const char *chat_id, const char *audio_path, json_node_t *metadata) {
    return gw_base_platform_adapter_default_send_voice(adapter, chat_id, audio_path, NULL, NULL, metadata);
}

/* SendResult helpers */

gw_send_result_t gw_send_result_new(bool success, const char *message_id, const char *error,
                                     json_node_t *raw_response, bool retryable) {
    gw_send_result_t result = {0};
    result.success = success;
    result.message_id = message_id ? strdup(message_id) : NULL;
    result.error = error ? strdup(error) : NULL;
    result.raw_response = raw_response;
    result.retryable = retryable;
    result.continuation_message_ids = NULL;
    result.continuation_count = 0;
    return result;
}

void gw_send_result_free(gw_send_result_t *result) {
    if (!result) return;
    free(result->message_id);
    free(result->error);
    if (result->raw_response) json_free(result->raw_response);
    for (size_t i = 0; i < result->continuation_count; i++) {
        free(result->continuation_message_ids[i]);
    }
    free(result->continuation_message_ids);
}

/* MessageEvent helpers */

gw_message_event_t *gw_message_event_new(void) {
    return calloc(1, sizeof(gw_message_event_t));
}

void gw_message_event_free(gw_message_event_t *event) {
    if (!event) return;
    free(event->text);
    if (event->source) json_free(event->source);
    if (event->raw_message) json_free(event->raw_message);
    free(event->message_id);
    for (size_t i = 0; i < event->media_count; i++) {
        free(event->media_urls[i]);
        free(event->media_types[i]);
    }
    free(event->media_urls);
    free(event->media_types);
    free(event->reply_to_message_id);
    free(event->reply_to_text);
    free(event->auto_skill);
    free(event->channel_prompt);
    free(event->channel_context);
    free(event);
}

/* Session/typing helpers */

/* Port of Python: _get_human_delay */
double gw_get_human_delay(void) {
    char *mode = getenv("SLERMES_HUMAN_DELAY_MODE");
    if (!mode || strcmp(mode, "off") == 0) return 0.0;
    
    if (strcmp(mode, "natural") == 0) {
        return 0.8 + (rand() / (double)RAND_MAX) * 1.7;  // 0.8-2.5s
    }
    
    int min_ms = 800, max_ms = 2500;
    char *min_env = getenv("SLERMES_HUMAN_DELAY_MIN_MS");
    if (min_env) min_ms = atoi(min_env);
    char *max_env = getenv("SLERMES_HUMAN_DELAY_MAX_MS");
    if (max_env) max_ms = atoi(max_env);
    
    return (min_ms + (rand() % (max_ms - min_ms + 1))) / 1000.0;
}

/* Port of Python: _reply_anchor_for_event */
char *gw_reply_anchor_for_event(const json_node_t *event_source, const char *reply_to_message_id) {
    if (!event_source) return reply_to_message_id ? strdup(reply_to_message_id) : NULL;
    
    // Extract platform and thread info from source
    // Simplified - would need full implementation
    return reply_to_message_id ? strdup(reply_to_message_id) : NULL;
}

/* Port of Python: _thread_metadata_for_source */
json_node_t *gw_thread_metadata_for_source(const json_node_t *source, const char *reply_to_message_id) {
    if (!source) return NULL;
    
    json_node_t *obj = json_object();
    if (!obj) return NULL;
    
    // Extract thread_id from source
    // Simplified
    return obj;
}

/* ---- batch70: gateway base pure helpers ---- */

static int gw70_is_ws(unsigned char c) {
    return c == ' ' || c == 9 || c == 10 || c == 13 || c == 11 || c == 12;
}

static void gw70_lower_copy(char *out, size_t cap, const char *s) {
    size_t p = 0;
    for (size_t i = 0; s && s[i] && p + 1 < cap; i++) {
        char c = s[i];
        if (c >= 'A' && c <= 'Z') c = (char)(c + 32);
        out[p++] = c;
    }
    out[p] = 0;
}

/* PoP: gw70_is_retryable_error_json @ BasePlatformAdapter._is_retryable_error
 * fx = {error:str|null} */
char *gw70_is_retryable_error_json(const json_t *fx) {
    const json_t *v = fx ? json_obj_get(fx, "error") : NULL;
    const char *err = (v && v->type == JSON_STRING && v->str_val) ? v->str_val : "";
    char low[2048];
    gw70_lower_copy(low, sizeof low, err);
    static const char *const pats[] = {
        "connecterror", "connectionerror", "connectionreset", "connectionrefused",
        "connecttimeout", "network", "broken pipe", "remotedisconnected", "eoferror", NULL};
    for (int i = 0; pats[i]; i++) {
        if (strstr(low, pats[i])) return strdup("True");
    }
    return strdup("False");
}

static const char *gw70_lstrip(const char *s) {
    while (*s && gw70_is_ws((unsigned char)*s)) s++;
    return s;
}

/* MessageEvent._command_text: lstrip, strip leading attachment refs, lstrip */
static void gw70_command_text(char *out, size_t cap, const char *text) {
    const char *s = gw70_lstrip(text ? text : "");
    for (;;) {
        char low[16];
        size_t i = 0;
        for (; s[i] && i < 8; i++) {
            char c = s[i];
            if (c >= 'A' && c <= 'Z') c = (char)(c + 32);
            low[i] = c;
        }
        low[i] = 0;
        int is_ref = strncmp(low, "@image:", 7) == 0 || strncmp(low, "@file:", 6) == 0 ||
                     strncmp(low, "@url:", 5) == 0;
        if (!is_ref) break;
        const char *nl = strchr(s, 10);
        if (!nl) { s += strlen(s); break; }
        s = gw70_lstrip(nl + 1);
    }
    snprintf(out, cap, "%s", s);
}

/* PoP: gw70_is_command_json @ MessageEvent.is_command
 * fx = {text:str|null, allow_gateway_control:bool} */
char *gw70_is_command_json(const json_t *fx) {
    const json_t *av = fx ? json_obj_get(fx, "allow_gateway_control") : NULL;
    int allow = (av && av->type == JSON_BOOL && av->bool_val);
    if (!allow) return strdup("False");
    const json_t *tv = fx ? json_obj_get(fx, "text") : NULL;
    char buf[4096];
    gw70_command_text(buf, sizeof buf, (tv && tv->type == JSON_STRING && tv->str_val) ? tv->str_val : "");
    return strdup(buf[0] == '/' ? "True" : "False");
}

static int gw70_match_restart(const char *lower_stripped) {
    const char *p = lower_stripped;
    /* optional "please" + whitespace */
    if (strncmp(p, "please", 6) == 0 && gw70_is_ws((unsigned char)p[6])) {
        p += 6;
        while (gw70_is_ws((unsigned char)*p)) p++;
    }
    if (strncmp(p, "restart", 7) != 0) return 0;
    p += 7;
    if (!gw70_is_ws((unsigned char)*p)) return 0;
    while (gw70_is_ws((unsigned char)*p)) p++;
    /* optional "the" + whitespace */
    if (strncmp(p, "the", 3) == 0 && gw70_is_ws((unsigned char)p[3])) {
        p += 3;
        while (gw70_is_ws((unsigned char)*p)) p++;
    }
    int ok = 0;
    if (strncmp(p, "gateway", 7) == 0) {
        p += 7;
        ok = 1;
    } else if (strncmp(p, "slermes", 6) == 0) {
        p += 6;
        ok = 1;
        if (gw70_is_ws((unsigned char)*p)) {
            const char *q = p;
            while (gw70_is_ws((unsigned char)*q)) q++;
            if (strncmp(q, "gateway", 7) == 0) {
                p = q + 7;
            }
        }
    }
    if (!ok) return 0;
    while (*p) {
        char c = *p;
        if (c == '.' || c == '!' || c == '?' || gw70_is_ws((unsigned char)c)) p++;
        else return 0;
    }
    return 1;
}

/* PoP: gw70_coerce_plaintext_json @ coerce_plaintext_gateway_command
 * fx = {message_type:str, text:str|null, chat_type:str|null}
 * Renders the resulting event text (or "None" when the text is null). */
char *gw70_coerce_plaintext_json(const json_t *fx) {
    const json_t *tv = json_obj_get(fx, "text");
    const char *orig = (tv && tv->type == JSON_STRING && tv->str_val) ? tv->str_val : NULL;
    const char *mt = NULL;
    {
        const json_t *mv = json_obj_get(fx, "message_type");
        mt = (mv && mv->type == JSON_STRING && mv->str_val) ? mv->str_val : "";
    }
    if (strcmp(mt, "TEXT") != 0) return strdup(orig ? orig : "None");
    /* text = (event.text or "").strip() */
    char stripped[4096];
    {
        const char *s = orig ? orig : "";
        while (*s && gw70_is_ws((unsigned char)*s)) s++;
        size_t len = strlen(s);
        while (len > 0 && gw70_is_ws((unsigned char)s[len - 1])) len--;
        if (len >= sizeof stripped) len = sizeof stripped - 1;
        memcpy(stripped, s, len);
        stripped[len] = 0;
    }
    if (stripped[0] == 0 || stripped[0] == '/') return strdup(orig ? orig : "None");
    const json_t *cv = json_obj_get(fx, "chat_type");
    const char *chat = (cv && cv->type == JSON_STRING && cv->str_val) ? cv->str_val : NULL;
    if (!chat || strcmp(chat, "dm") != 0) return strdup(orig ? orig : "None");
    char low[4096];
    gw70_lower_copy(low, sizeof low, stripped);
    if (gw70_match_restart(low)) return strdup("/restart");
    return strdup(orig ? orig : "None");
}

/* PoP: gw70_session_task_stale_json @ BasePlatformAdapter._session_task_is_stale
 * fx = {tasks:{key:{done:bool|null}}, key:str} */
char *gw70_session_task_stale_json(const json_t *fx) {
    const json_t *kv = json_obj_get(fx, "key");
    const char *key = (kv && kv->type == JSON_STRING && kv->str_val) ? kv->str_val : "";
    const json_t *tasks = json_obj_get(fx, "tasks");
    const json_t *t = (tasks && tasks->type == JSON_OBJECT) ? json_obj_get(tasks, key) : NULL;
    if (!t || t->type != JSON_OBJECT) return strdup("False");
    const json_t *done = json_obj_get(t, "done");
    if (done && done->type == JSON_BOOL && done->bool_val) return strdup("True");
    return strdup("False");
}

/* ---- batch71: channel prompt/skills resolution + inbound media cap ---- */

static void gw71_py_str(char *out, size_t cap, const json_t *v) {
    out[0] = 0;
    if (!v || v->type == JSON_NULL) { snprintf(out, cap, "None"); return; }
    if (v->type == JSON_STRING) { snprintf(out, cap, "%s", v->str_val ? v->str_val : ""); return; }
    if (v->type == JSON_BOOL) { snprintf(out, cap, "%s", v->bool_val ? "True" : "False"); return; }
    if (v->type == JSON_NUMBER) {
        double d = v->num_val;
        long long iv = (long long)d;
        if ((double)iv == d && d > -1.0e16 && d < 1.0e16) snprintf(out, cap, "%lld", iv);
        else snprintf(out, cap, "%.17g", d);
        return;
    }
    snprintf(out, cap, "None");
}

static char *gw71_stripped(const json_t *v) {
    char buf[2048];
    gw71_py_str(buf, sizeof buf, v);
    const char *p = buf;
    while (*p && gw70_is_ws((unsigned char)*p)) p++;
    size_t len = strlen(p);
    while (len > 0 && gw70_is_ws((unsigned char)p[len - 1])) len--;
    char *out = (char *)malloc(len + 1);
    if (!out) return strdup("");
    memcpy(out, p, len);
    out[len] = 0;
    return out;
}

static int gw71_key_truthy(const json_t *v) {
    if (!v || v->type == JSON_NULL) return 0;
    if (v->type == JSON_STRING) return v->str_val && v->str_val[0] != 0;
    if (v->type == JSON_BOOL) return v->bool_val;
    if (v->type == JSON_NUMBER) return v->num_val != 0.0;
    return 1;
}

/* PoP: gw71_resolve_channel_prompt_json @ resolve_channel_prompt
 * fx = {config_extra:{...}, channel_id:any, parent_id:any}
 * Renders the prompt string, or "None". */
char *gw71_resolve_channel_prompt_json(const json_t *fx) {
    const json_t *extra = json_obj_get(fx, "config_extra");
    const json_t *prompts = (extra && extra->type == JSON_OBJECT) ? json_obj_get(extra, "channel_prompts") : NULL;
    int prompts_falsy = !prompts || prompts->type == JSON_NULL ||
        (prompts->type == JSON_BOOL && !prompts->bool_val) ||
        (prompts->type == JSON_NUMBER && prompts->num_val == 0.0) ||
        (prompts->type == JSON_STRING && (!prompts->str_val || prompts->str_val[0] == 0)) ||
        (prompts->type == JSON_ARRAY && prompts->c.count == 0);
    if (prompts_falsy) prompts = NULL;
    if (prompts && prompts->type != JSON_OBJECT) return strdup("None");
    const json_t *keys[2] = {json_obj_get(fx, "channel_id"), json_obj_get(fx, "parent_id")};
    for (int i = 0; i < 2; i++) {
        if (!prompts || !gw71_key_truthy(keys[i])) continue;
        char kbuf[512];
        gw71_py_str(kbuf, sizeof kbuf, keys[i]);
        const json_t *prompt = json_obj_get(prompts, kbuf);
        if (!prompt || prompt->type == JSON_NULL) continue;
        char *stripped = gw71_stripped(prompt);
        if (stripped[0] != 0) return stripped;
        free(stripped);
    }
    return strdup("None");
}

static void gw71_json_escape(char *out, size_t cap, size_t *pos, const char *s) {
    size_t p = *pos;
    if (p + 1 < cap) out[p++] = '"';
    for (size_t i = 0; s && s[i]; i++) {
        unsigned char c = (unsigned char)s[i];
        char tmp[8];
        const char *rep = NULL;
        char one[2];
        one[0] = (char)c; one[1] = 0;
        if (c == '"') rep = "\\\"";
        else if (c == 92) rep = "\\\\";
        else if (c == 10) rep = "\\n";
        else if (c == 13) rep = "\\r";
        else if (c == 9) rep = "\\t";
        else if (c < 0x20) { snprintf(tmp, sizeof tmp, "\\u%04x", c); rep = tmp; }
        else rep = one;
        size_t rl = strlen(rep);
        if (p + rl + 2 < cap) { memcpy(out + p, rep, rl); p += rl; }
    }
    if (p + 1 < cap) out[p++] = '"';
    out[p] = 0;
    *pos = p;
}

static char *gw71_render_str_list(char **items, size_t n) {
    char *out = (char *)malloc(8192);
    if (!out) return strdup("null");
    size_t pos = 0;
    out[pos++] = '[';
    for (size_t i = 0; i < n; i++) {
        if (i) { out[pos++] = ','; out[pos++] = ' '; }
        gw71_json_escape(out, 8192, &pos, items[i]);
    }
    out[pos++] = ']';
    out[pos] = 0;
    return out;
}

/* PoP: gw71_resolve_channel_skills_json @ resolve_channel_skills
 * fx = {config_extra:{...}, channel_id:any, parent_id:any}
 * Renders "null" or the json list rendering. */
char *gw71_resolve_channel_skills_json(const json_t *fx) {
    const json_t *extra = json_obj_get(fx, "config_extra");
    const json_t *bindings = (extra && extra->type == JSON_OBJECT) ? json_obj_get(extra, "channel_skill_bindings") : NULL;
    int bindings_falsy = !bindings || bindings->type == JSON_NULL ||
        (bindings->type == JSON_BOOL && !bindings->bool_val) ||
        (bindings->type == JSON_NUMBER && bindings->num_val == 0.0) ||
        (bindings->type == JSON_STRING && (!bindings->str_val || bindings->str_val[0] == 0)) ||
        (bindings->type == JSON_ARRAY && bindings->c.count == 0);
    if (bindings_falsy || bindings->type != JSON_ARRAY) return strdup("null");
    const json_t *keys[2] = {json_obj_get(fx, "channel_id"), json_obj_get(fx, "parent_id")};
    for (int ki = 0; ki < 2; ki++) {
        if (!gw71_key_truthy(keys[ki])) continue;
        char wanted[512];
        gw71_py_str(wanted, sizeof wanted, keys[ki]);
        for (size_t ei = 0; ei < bindings->c.count; ei++) {
            const json_t *entry = bindings->c.items[ei];
            if (!entry || entry->type != JSON_OBJECT) continue;
            const json_t *idv = json_obj_get(entry, "id");
            char idbuf[512];
            if (!idv || idv->type == JSON_NULL) {
                /* entry.get("id", "") -> "" (missing) or None */
                snprintf(idbuf, sizeof idbuf, "%s", idv ? "None" : "");
            } else {
                gw71_py_str(idbuf, sizeof idbuf, idv);
            }
            if (strcmp(idbuf, wanted) != 0) continue;
            const json_t *skills = json_obj_get(entry, "skills");
            int skills_falsy = !skills || skills->type == JSON_NULL ||
                (skills->type == JSON_BOOL && !skills->bool_val) ||
                (skills->type == JSON_NUMBER && skills->num_val == 0.0) ||
                (skills->type == JSON_STRING && (!skills->str_val || skills->str_val[0] == 0)) ||
                (skills->type == JSON_ARRAY && skills->c.count == 0);
            if (skills_falsy) skills = json_obj_get(entry, "skill");
            if (skills && skills->type == JSON_STRING && skills->str_val) {
                char *one = gw71_stripped(skills);
                if (one[0] != 0) {
                    char *arr[1] = {one};
                    char *r = gw71_render_str_list(arr, 1);
                    free(one);
                    return r;
                }
                free(one);
                return strdup("null");
            }
            if (skills && skills->type == JSON_ARRAY && skills->c.count > 0) {
                char **items = (char **)calloc(skills->c.count, sizeof(char *));
                size_t n = 0;
                for (size_t si = 0; si < skills->c.count; si++) {
                    const json_t *sv = skills->c.items[si];
                    if (!sv || sv->type != JSON_STRING || !sv->str_val) continue;
                    char *st = gw71_stripped(sv);
                    if (st[0] == 0) { free(st); continue; }
                    int dup = 0;
                    for (size_t d = 0; d < n; d++) if (strcmp(items[d], st) == 0) { dup = 1; break; }
                    if (dup) { free(st); continue; }
                    items[n++] = st;
                }
                if (n == 0) {
                    free(items);
                    return strdup("null");
                }
                char *r = gw71_render_str_list(items, n);
                for (size_t d = 0; d < n; d++) free(items[d]);
                free(items);
                return r;
            }
            /* neither str nor nonempty list: keep scanning this wanted id */
        }
    }
    return strdup("null");
}

static int gw71_py_int_str(const char *s, long long *out) {
    const char *p = s;
    while (*p == ' ' || *p == 9 || *p == 10 || *p == 13 || *p == 11 || *p == 12) p++;
    const char *e = p + strlen(p);
    while (e > p && (e[-1] == ' ' || e[-1] == 9 || e[-1] == 10 || e[-1] == 13 || e[-1] == 11 || e[-1] == 12)) e--;
    if (e <= p) return 0;
    int neg = 0;
    if (*p == '+' || *p == '-') { neg = (*p == '-'); p++; }
    if (p >= e) return 0;
    long long v = 0;
    int digits = 0;
    int prev_us = 1;
    for (const char *q = p; q < e; q++) {
        if (*q >= '0' && *q <= '9') {
            if (digits > 17) return 0;
            v = v * 10 + (*q - '0');
            digits++;
            prev_us = 0;
        } else if (*q == '_') {
            if (prev_us) return 0;
            prev_us = 1;
        } else {
            return 0;
        }
    }
    if (digits == 0 || prev_us) return 0;
    *out = neg ? -v : v;
    return 1;
}

/* PoP: gw71_get_inbound_media_max_bytes_json @ get_inbound_media_max_bytes
 * fx = {section:any} -> int(...) of section["max_inbound_media_bytes"] or the
 * 128MiB default on KeyError/TypeError/ValueError. */
char *gw71_get_inbound_media_max_bytes_json(const json_t *fx) {
    const long long DEFAULT_BYTES = 134217728LL;
    const json_t *sec = json_obj_get(fx, "section");
    const json_t *v = (sec && sec->type == JSON_OBJECT) ? json_obj_get(sec, "max_inbound_media_bytes") : NULL;
    /* section["..."] on a non-dict raises TypeError -> default; missing key -> KeyError -> default */
    if (!sec || sec->type != JSON_OBJECT || !v) {
        char buf[32];
        snprintf(buf, sizeof buf, "%lld", DEFAULT_BYTES);
        return strdup(buf);
    }
    long long out = 0;
    int ok = 0;
    if (v->type == JSON_BOOL) { out = v->bool_val ? 1 : 0; ok = 1; }
    else if (v->type == JSON_NUMBER) { out = (long long)v->num_val; ok = 1; }
    else if (v->type == JSON_STRING && v->str_val) {
        ok = gw71_py_int_str(v->str_val, &out);
    }
    if (!ok) out = DEFAULT_BYTES;
    char buf[32];
    snprintf(buf, sizeof buf, "%lld", out);
    return strdup(buf);
}

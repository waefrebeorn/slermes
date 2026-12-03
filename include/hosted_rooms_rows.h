/* hosted_rooms_rows.h -- row-to-record transforms from gateway/hosted_rooms.py.
 *
 * These are the pure half of the module: given one row's columns, produce the dict Python builds.
 * They live apart from hosted_rooms_gaps3.c because that file pulls in sqlite3.h for its statement
 * work while these need only libjson -- and a gate that has to link SQLite just to render a dict
 * is a gate nobody runs.
 */
#ifndef HOSTED_ROOMS_ROWS_H
#define HOSTED_ROOMS_ROWS_H

/* _room_from_row(row, *, idempotent=False): the row's columns as a dict.
 * `row` is the row's columns as a JSON object. Returns a malloc'd JSON string, or NULL when the
 * text is not a JSON object (Python would raise; a NULL here means "refused"). */
char *room_from_row(const char *row, int idempotent);

/* user_event_id(client_event_id): "user:" + sha256 hex of the validated event id, or the
 * ERROR:HostedRoomError marker Python raises with. */
char *user_event_id(const char *client_event_id);

/* _validate_actor(value, kind): the canonical actor JSON, or the ERROR:HostedRoomError marker. */
char *validate_actor(const char *value, const char *kind);

/* _event_from_row(row, *, idempotent=False): same, for the event table. */
char *event_from_row(const char *row, int idempotent);

#endif /* HOSTED_ROOMS_ROWS_H */

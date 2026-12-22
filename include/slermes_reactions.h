/* slermes_reactions.h */
#ifndef SLERMES_REACTIONS_H
#define SLERMES_REACTIONS_H
#include <stdbool.h>
#include <stddef.h>

/* Return "vibe" if text contains an affection reaction, else NULL. */
extern const char *reactions_detect(const char *text);

#endif

#ifndef SLERMES_PCRE2_COMPAT_H
#define SLERMES_PCRE2_COMPAT_H

/* A PCRE2-compatible surface over slermes' own regex engine.
 *
 * Six files in the tree match text with PCRE2, and that turned into libpcre2-8-0.dll sitting beside
 * the shipped binary. The engine in lib/libregex already does everything those call sites need --
 * caseless, multiline, dotall, anchored, captures with offsets, substitution -- so this header is
 * the PCRE2 spelling of the same calls, and no call site changed.
 *
 * Only the 8-bit code unit width is provided; nothing in the tree asks for another.
 */

#include <stddef.h>
#include <stdint.h>

typedef size_t PCRE2_SIZE;
typedef unsigned char PCRE2_UCHAR;
typedef unsigned char PCRE2_UCHAR8;
typedef const unsigned char *PCRE2_SPTR;
typedef const unsigned char *PCRE2_SPTR8;

typedef struct pcre2_real_code_8 pcre2_code_8;
typedef struct pcre2_real_match_data_8 pcre2_match_data_8;
typedef struct pcre2_real_match_context_8 pcre2_match_context_8;
typedef struct pcre2_real_compile_context_8 pcre2_compile_context_8;

typedef pcre2_code_8 pcre2_code;
typedef pcre2_match_data_8 pcre2_match_data;
typedef pcre2_match_context_8 pcre2_match_context;
typedef pcre2_compile_context_8 pcre2_compile_context;

#define PCRE2_ZERO_TERMINATED (~(PCRE2_SIZE)0)
#define PCRE2_UNSET           (~(PCRE2_SIZE)0)

#define PCRE2_ANCHORED 0x80000000u
#define PCRE2_CASELESS 0x00000008u
#define PCRE2_DOTALL   0x00000020u
#define PCRE2_MULTILINE 0x00000400u
#define PCRE2_UCP      0x00020000u
#define PCRE2_UTF      0x00080000u

#define PCRE2_SUBSTITUTE_GLOBAL          0x00000100u
#define PCRE2_SUBSTITUTE_EXTENDED        0x00000200u
#define PCRE2_SUBSTITUTE_UNSET_EMPTY     0x00000400u
#define PCRE2_SUBSTITUTE_UNKNOWN_UNSET   0x00000800u
#define PCRE2_SUBSTITUTE_OVERFLOW_LENGTH 0x00001000u

#define PCRE2_ERROR_NOMATCH  (-1)
#define PCRE2_ERROR_NOMEMORY (-48)
#define PCRE2_ERROR_BADOPTION (-34)

pcre2_code_8 *pcre2_compile_8(PCRE2_SPTR8 pattern, PCRE2_SIZE length, uint32_t options,
                              int *errorcode, PCRE2_SIZE *erroroffset, pcre2_compile_context *ccontext);
void pcre2_code_free_8(pcre2_code_8 *code);
int pcre2_get_error_message_8(int errorcode, PCRE2_UCHAR *buffer, PCRE2_SIZE bufflen);

pcre2_match_data_8 *pcre2_match_data_create_from_pattern_8(const pcre2_code_8 *code,
                                                          pcre2_match_context *mcontext);
void pcre2_match_data_free_8(pcre2_match_data_8 *match_data);
PCRE2_SIZE *pcre2_get_ovector_pointer_8(pcre2_match_data_8 *match_data);

int pcre2_match_8(const pcre2_code_8 *code, PCRE2_SPTR8 subject, PCRE2_SIZE length,
                  PCRE2_SIZE startoffset, uint32_t options, pcre2_match_data_8 *match_data,
                  pcre2_match_context *mcontext);

int pcre2_substitute_8(const pcre2_code_8 *code, PCRE2_SPTR8 subject, PCRE2_SIZE length,
                       PCRE2_SIZE startoffset, uint32_t options, pcre2_match_data_8 *match_data,
                       pcre2_match_context *mcontext, PCRE2_SPTR8 replacement, PCRE2_SIZE rlength,
                       PCRE2_UCHAR *outputbuffer, PCRE2_SIZE *outlengthptr);

/* 8 is the only supported width, so the unsuffixed names are the 8-bit ones. */
#define pcre2_compile                       pcre2_compile_8
#define pcre2_code_free                     pcre2_code_free_8
#define pcre2_get_error_message             pcre2_get_error_message_8
#define pcre2_match_data_create_from_pattern pcre2_match_data_create_from_pattern_8
#define pcre2_match_data_free               pcre2_match_data_free_8
#define pcre2_get_ovector_pointer           pcre2_get_ovector_pointer_8
#define pcre2_match                         pcre2_match_8
#define pcre2_substitute                    pcre2_substitute_8

#endif

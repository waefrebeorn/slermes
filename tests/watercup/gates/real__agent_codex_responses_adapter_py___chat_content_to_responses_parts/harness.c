/* gate: _chat_content_to_responses_parts -> adapter json port. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"
#include "codex_responses_adapter.h"
int main(int argc,char**argv){ if(argc<3)return 2;
 for(int i=2;i<argc;i++){ char *err=NULL; json_t *fx=json_parse(argv[i],&err);
  json_node_t *content=fx?json_object_get(fx,"content"):NULL;
  const char *role=fx?json_get_str(fx,"role","user"):"user";
  WCUP_BEGIN("_chat_content_to_responses_parts");
  json_node_t *out=chat_content_to_responses_parts(content,role);
  char *r=out?json_serialize(out):strdup("ERROR:ValueError"); WCUP_VALSTR(r?r:"ERROR:ValueError");
  char cup[32]; WCUP_FINALIZE(cup,sizeof cup); printf("%s\n",cup);
  WCUP_END("_chat_content_to_responses_parts"); free(r); if(out) json_free(out); if (fx) json_free(fx);} return 0;}

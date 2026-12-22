/* gate: _chat_messages_to_responses_input -> adapter json port. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"
#include "codex_responses_adapter.h"
int main(int argc,char**argv){ if(argc<3)return 2;
 for(int i=2;i<argc;i++){ char *err=NULL; json_t *fx=json_parse(argv[i],&err);
  json_node_t *msgs=fx?json_object_get(fx,"messages"):NULL;
  json_node_t *ikn=fx?json_object_get(fx,"issuer_kind"):NULL;
  json_node_t *imn=fx?json_object_get(fx,"issuer_model"):NULL;
  const char *ik=(ikn&&ikn->type==JSON_STRING)?json_string_value(ikn):NULL;
  const char *im=(imn&&imn->type==JSON_STRING)?json_string_value(imn):NULL;
  int drop=fx?json_get_bool(fx,"drop",false):0;
  int rr=fx?json_get_bool(fx,"replay_reasoning",true):1;
  int elig=fx?json_get_bool(fx,"eligible",false):0;
  WCUP_BEGIN("_chat_messages_to_responses_input");
  json_node_t *out=chat_messages_to_responses_input(msgs,0,drop,rr,ik,im,elig);
  char *r=out?json_serialize(out):strdup("ERROR:ValueError"); WCUP_VALSTR(r?r:"ERROR:ValueError");
  char cup[32]; WCUP_FINALIZE(cup,sizeof cup); printf("%s\n",cup);
  WCUP_END("_chat_messages_to_responses_input"); free(r); if(out) json_free(out); if (fx) json_free(fx);} return 0;}

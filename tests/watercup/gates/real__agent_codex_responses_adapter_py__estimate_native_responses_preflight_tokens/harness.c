/* gate: estimate_native_responses_preflight_tokens -> adapter port. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"
#include "codex_responses_adapter.h"
int main(int argc,char**argv){ if(argc<3)return 2;
 for(int i=2;i<argc;i++){ char *err=NULL; json_t *fx=json_parse(argv[i],&err);
  json_node_t *agent=fx?json_object_get(fx,"agent"):NULL;
  json_node_t *msgs=fx?json_object_get(fx,"messages"):NULL;
  json_node_t *spn=fx?json_object_get(fx,"system_prompt"):NULL;
  const char *sp=(spn&&spn->type==JSON_STRING)?json_string_value(spn):"";
  json_node_t *tools=fx?json_object_get(fx,"tools"):NULL;
  int is_none=1;
  WCUP_BEGIN("estimate_native_responses_preflight_tokens");
  long long r=estimate_native_responses_preflight_tokens(agent,msgs,sp,tools,&is_none);
  char nbuf[32]; if(!is_none) snprintf(nbuf,sizeof(nbuf),"%lld",r);
  WCUP_VALSTR(is_none?"null":nbuf);
  char cup[32]; WCUP_FINALIZE(cup,sizeof cup); printf("%s\n",cup);
  WCUP_END("estimate_native_responses_preflight_tokens"); if (fx) json_free(fx);} return 0;}

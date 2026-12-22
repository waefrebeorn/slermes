#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"
extern const char *msf_prompt_auth_credentials_choice(long curses_idx, const char *ask_raw);
int main(int argc,char**argv){ if(argc<3)return 2;
 for(int i=2;i<argc;i++){ char *err=NULL; json_t *fx=json_parse(argv[i],&err);
  json_node_t *cn=fx?json_object_get(fx,"curses"):NULL;
  long curses=(cn&&cn->type==JSON_NUMBER)?(long)cn->num_val:-1;
  json_node_t *an=fx?json_object_get(fx,"ask"):NULL;
  const char *ask=(an&&an->type==JSON_STRING)?json_string_value(an):NULL;
  WCUP_BEGIN("_prompt_auth_credentials_choice");
  const char *r=msf_prompt_auth_credentials_choice(curses,ask); WCUP_VALSTR(r?r:"ERROR:IndexError");
  char cup[32]; WCUP_FINALIZE(cup,sizeof cup); printf("%s\n",cup);
  WCUP_END("_prompt_auth_credentials_choice"); if (fx) json_free(fx);} return 0;}

/* gate: _foreign_db_holder_pids -> foreign_db_holder_pids */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"
extern char *foreign_db_holder_pids(const char *path);
int main(int argc,char**argv){ if(argc<3)return 2;
 for(int i=2;i<argc;i++){ WCUP_BEGIN("_foreign_db_holder_pids");
  char *r=foreign_db_holder_pids(argv[i]); WCUP_VALSTR(r?r:""); free(r);
  char cup[32]; WCUP_FINALIZE(cup,sizeof cup); printf("%s\n",cup);
  WCUP_END("_foreign_db_holder_pids");} return 0;}

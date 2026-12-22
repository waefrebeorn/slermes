/* gate: _in_excluded_root_dir -> in_excluded_root_dir */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"
extern int in_excluded_root_dir(const char *path);
int main(int argc,char**argv){ if(argc<3)return 2;
 for(int i=2;i<argc;i++){ WCUP_BEGIN("_in_excluded_root_dir");
  int r=in_excluded_root_dir(argv[i]); WCUP_VALSTR(r<0?"ERROR:IndexError":(r?"true":"false"));
  char cup[32]; WCUP_FINALIZE(cup,sizeof cup); printf("%s\n",cup);
  WCUP_END("_in_excluded_root_dir");} return 0;}

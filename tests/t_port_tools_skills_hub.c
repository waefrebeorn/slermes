/* AUTO-GENERATED oracle harness for tools_skills_hub (gen_oracle.py). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
/* This said #include "port_skills_hub.c", a file that exists NOWHERE in the tree -- so this harness had never compiled
 * since it was generated (no runner builds tests/t_*.c, so nothing noticed). The implementation lives in
 * src/tools/skills_hub.c; declare it and link the object, as the generated gate harness does. */
extern bool skills_hub_is_available(void);

static const char *js(const char *s){
  static char b[4][4096]; static int t=0; t=(t+1)&3; char *q=b[t]; *q++='"';
  if(s) for(const char *p=s;*p&&(q-b[t])<4000;p++){unsigned char c=*p;
    if(c=='"'||c=='\\'){*q++='\\';*q++=c;}
    else if(c=='\n'){*q++='\\';*q++='n';}
    else if(c=='\t'){*q++='\\';*q++='t';}
    else if(c<' '){*q++='\\';*q++='u';*q++='0';*q++='0';*q++=(c>15?'1':'0');*q++=(c%16<10?c%16+'0':c%16-10+'a');}
    else *q++=c;}
  *q++='"'; *q=0; return b[t];
}
int main(void){
  setvbuf(stdout, NULL, _IOFBF, 1u << 20);
  printf("{\"func\":\"skills_hub_is_available\",\"ret\":%d}\n", (int)skills_hub_is_available());
  return 0;
}

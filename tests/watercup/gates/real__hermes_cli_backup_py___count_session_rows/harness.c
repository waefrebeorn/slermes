/* gate: _count_session_rows -> backup_gaps port. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
#include "watercup.h"
#include "slermes_json.h"
#include "libdb/sqlite3.h"
extern int count_session_rows(const char *db_path, long *out_sessions, long *out_messages);
int main(int argc,char**argv){ if(argc<3)return 2;
 for(int i=2;i<argc;i++){ char *err=NULL; json_t *fx=json_parse(argv[i],&err);
  const char *kind="missing"; long ns=0, nm=0;
  json_node_t *kn=fx?json_object_get(fx,"kind"):NULL;
  if(kn&&kn->type==JSON_STRING) kind=json_string_value(kn);
  json_node_t *nn=fx?json_object_get(fx,"sessions"):NULL;
  json_node_t *mn=fx?json_object_get(fx,"messages"):NULL;
  long n_sess=(nn&&nn->type==JSON_NUMBER)?(long)nn->num_val:0;
  long n_msg=(mn&&mn->type==JSON_NUMBER)?(long)mn->num_val:0;
  char tmpl[]="wc_db_XXXXXX";
  char *td=mkdtemp(tmpl);
  char path[512]; path[0]='\0';
  if(td) snprintf(path,sizeof(path),"%s/state.db",td);
  if(td && strcmp(kind,"db")==0){
    sqlite3 *db=NULL;
    if(sqlite3_open(path,&db)==SQLITE_OK){
      char *em=NULL;
      sqlite3_exec(db,"CREATE TABLE sessions(id INTEGER); CREATE TABLE messages(id INTEGER);",NULL,NULL,&em);
      for(long k=0;k<n_sess;k++) sqlite3_exec(db,"INSERT INTO sessions VALUES(1);",NULL,NULL,NULL);
      for(long k=0;k<n_msg;k++) sqlite3_exec(db,"INSERT INTO messages VALUES(1);",NULL,NULL,NULL);
      sqlite3_close(db);
    }
  } else if(td && strcmp(kind,"garbage")==0){
    FILE *f=fopen(path,"wb"); if(f){ fputs("not a sqlite file at all",f); fclose(f); }
  } else if(td && strcmp(kind,"empty")==0){
    sqlite3 *db=NULL; if(sqlite3_open(path,&db)==SQLITE_OK) sqlite3_close(db);
  }
  long os_=0, om=0; int ok=0;
  if(td) ok=count_session_rows(path,&os_,&om);
  WCUP_BEGIN("_count_session_rows");
  char nb[64]; if(ok) snprintf(nb,sizeof(nb),"%ld,%ld",os_,om);
  WCUP_VALSTR(ok?nb:"null");
  char cup[32]; WCUP_FINALIZE(cup,sizeof cup); printf("%s\n",cup);
  WCUP_END("_count_session_rows");
  if(td){ unlink(path); rmdir(td); }
  if (fx) json_free(fx);} return 0;}

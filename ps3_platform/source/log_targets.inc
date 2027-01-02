static const char *log_label="LOGS UNAVAILABLE";
static int juliet_logs(const char *const paths[4]){
 static const char *labels[]={"LOGS USB000 JULIET_LOGS","LOGS USB001 JULIET_LOGS","LOGS HDD USRDIR LOGS","LOGS HDD TMP SCPJ00410 LOGS"};
 for(unsigned i=0;i<4;i++){
  if(!pl_open(paths[i],"SCPJ00410 Alpha 4 Juliet"))continue;
  log_label=labels[i];
  pl_event(PL_INFO,"STARTUP","log directory %s",paths[i]);
  return 1;
 }
 return 0;
}

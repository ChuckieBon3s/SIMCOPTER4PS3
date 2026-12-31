/* Win32 wsprintfA: x86 cdecl, 32-bit little-endian guest arguments.
 * No guest-controlled format is passed to a native variadic function. */
static unsigned ws_number(uint32_t *p){unsigned n=0;while(MEM8(*p)>='0'&&MEM8(*p)<='9'){unsigned d=MEM8((*p)++)-'0';n=n>1024?1025:n*10+d;}return n;}
static int ws_format(uint32_t dst,uint32_t fmt){
 char out[1024];unsigned used=0,arg=3;uint32_t p=fmt;
#define WS_PUT(ch) do{if(used>=sizeof out-1)goto fail;out[used++]=(char)(ch);}while(0)
 while(MEM8(p)){
  unsigned ch=MEM8(p++);if(ch!='%'){WS_PUT(ch);continue;}if(MEM8(p)=='%'){p++;WS_PUT('%');continue;}
  int left=0,zero=0,alt=0;for(;;){ch=MEM8(p);if(ch=='-')left=1;else if(ch=='0')zero=1;else if(ch=='#')alt=1;else break;p++;}
  unsigned width=ws_number(&p),prec=0;int hasprec=0;if(MEM8(p)=='.'){p++;hasprec=1;prec=ws_number(&p);}if(width>1023||prec>1023)goto fail;
  unsigned len=0;if(MEM8(p)=='h'||MEM8(p)=='l')len=MEM8(p++);ch=MEM8(p++);
  if(!ch)goto fail;
  if(ch!='s'&&ch!='c'&&ch!='d'&&ch!='i'&&ch!='u'&&ch!='x'&&ch!='X'&&ch!='p')goto fail;
  uint32_t v=ARG(arg++);char tmp[1024],digits[32];unsigned n=0,lead=0,padzero=0;
  if(ch=='s') {if(len=='l')goto fail; if(!v){memcpy(tmp,"(null)",6);n=hasprec&&prec<6?prec:6;}else while(n<(hasprec?prec:1023)&&MEM8(v+n)){tmp[n]=MEM8(v+n);n++;}zero=0;}
  else if(ch=='c'){if(len=='l')goto fail;tmp[n++]=(char)v;zero=0;}
  else {unsigned base=(ch=='x'||ch=='X'||ch=='p')?16:10;int neg=0;if(len=='h')v=(ch=='d'||ch=='i')?(uint32_t)(int32_t)(int16_t)v:(uint16_t)v;
   if((ch=='d'||ch=='i')&&(v&0x80000000u)){neg=1;v=0u-v;}uint32_t orig=v;unsigned k=0;const char *alphabet=ch=='X'||ch=='p'?"0123456789ABCDEF":"0123456789abcdef";
   if(v||!hasprec||prec)do{digits[k++]=alphabet[v%base];v/=base;}while(v);
   if(neg)tmp[n++]='-';if(alt&&base==16&&orig&&ch!='p'){tmp[n++]='0';tmp[n++]=(char)ch;}lead=n;
   if(ch=='p'){hasprec=1;prec=8;}if(hasprec&&prec>k)padzero=prec-k;
   while(k)tmp[n++]=digits[--k];
  }
  unsigned pad=width>n+padzero?width-n-padzero:0;
  if(!left&&!(zero&&!hasprec))while(pad){WS_PUT(' ');pad--;}
  for(unsigned i=0;i<lead;i++)WS_PUT(tmp[i]);
  if(!left&&zero&&!hasprec)while(pad){WS_PUT('0');pad--;}
  while(padzero){WS_PUT('0');padzero--;}
  for(unsigned i=lead;i<n;i++)WS_PUT(tmp[i]);
  if(left)while(pad){WS_PUT(' ');pad--;}
 }
 out[used]=0;memcpy(hle_bounded_ptr(dst,used+1),out,used+1);return (int)used;
 fail: MEM8(dst)=0;return -1;
#undef WS_PUT
}

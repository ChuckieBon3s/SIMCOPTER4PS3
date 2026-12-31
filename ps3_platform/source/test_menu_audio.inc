/* Check the actual buffer populated by sub_00458FB0 before testing Play. */
static int menu_audio_reference(void){
 test_menu=1;
 pl_open("full/hostlogs","menu audio reference");
 int reached=boot("full/pkg/USRDIR/INIT.DAT");
 printf("WinMain checkpoint=%d stop=%s %08x imports=%u calls=%u\n",reached,reason,stop_va,import_count,calls);
 pl_close();
 if(!reached||!first_ok||!second_ok||strcmp(reason,"MENU CHECK")||(desktop&&!desktop_frames))return 2;
 printf("PASS visible menu, Down changes selection, SDL frames=%u\n",desktop_frames);
 if(!voices[0].playing)return 12;
 puts("PASS guest started menu sound");
 for(unsigned i=0;i<VOICES;i++)voices[i].playing=0;
 if(setjmp(unwind))return 3;
 Voice *s=&voices[0];
 if(!s->refs||s->locked||s->size!=6321||s->rate!=11025||s->bits!=8||s->channels!=1)return 4;
 unsigned char original[6321];
 FILE *f=fopen("full/pkg/USRDIR/game/SIMCOPTER/SOUND/MENU.WAV","rb");
 if(!f)return 5;
 int valid=!fseek(f,44,SEEK_SET)&&fread(original,1,sizeof original,f)==sizeof original;
 fclose(f);
 if(!valid||memcmp(original,mem+s->addr,sizeof original))return 6;
 puts("PASS lifted menu load matches all 6321 PCM bytes across the MMIO page boundary");
 uint32_t obj=VOICE_BASE;
 if(INV(METHOD(obj,12),obj,0,0,0))return 7;
 for(unsigned i=0;i<sizeof original;i++){
  int16_t samples[8]={0};sc_pcm_mix(samples,4);
  for(unsigned j=0;j<8;j++)if(samples[j]!=((int)original[i]-128)*256)return 8;
 }
 if(s->playing||s->phase)return 9;
 if(INV(METHOD(obj,12),obj,0,0,1)||INV(METHOD(obj,13),obj,6320))return 10;
 int16_t loop[16]={0};sc_pcm_mix(loop,8);
 if(!s->playing||s->phase!=44100||INV(METHOD(obj,18),obj)||s->playing)return 11;
 puts("PASS test-triggered Play, 25284 stereo frames at 44100 Hz, loop and stop");
 return 0;
}

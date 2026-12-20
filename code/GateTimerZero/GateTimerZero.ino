// Waveshare RP2040-Zero, Arduino-Pico core. USB power. Stage 1 LCD, 2 inputs, 3 timing.
#include <Arduino.h>
#include <LiquidCrystal.h>
constexpr int STAGE=3;
constexpr byte S=6,F=7,KEY=15,RESET_KEY=14;
LiquidCrystal lcd(0,1,2,3,4,5);
enum Phase {WAITING,READY,RUNNING,DONE};
volatile Phase phase=WAITING;
volatile uint32_t began,elapsed;
volatile bool announce=false;
bool automatic=false;
// Set the two blocked levels after checking the actual receivers in stage 2.
constexpr int START_BLOCKED=LOW, FINISH_BLOCKED=LOW;
bool active(byte p){
 return digitalRead(p)==(p==S?START_BLOCKED:p==F?FINISH_BLOCKED:LOW);
}
bool clearInputs(){return !active(RESET_KEY)&&!active(KEY)&&!active(F)&&(!automatic||!active(S));}
void trigger(){
 if(phase!=READY||active(RESET_KEY)||active(F))return;
 began=micros();phase=RUNNING;announce=true;
}
void gateStart(){if(automatic)trigger();}
void keyStart(){if(!automatic)trigger();}
void stopRun(){
 if(phase!=RUNNING)return;
 elapsed=micros()-began;phase=DONE;
}
void row(int i,const char *text){
 lcd.setCursor(0,i);int n=0;
 while(*text&&n<16){lcd.write(*text++);n++;}
 while(n++<16)lcd.write(' ');
}
void setup(){
 Serial.begin(115200);
 lcd.begin(16,2);
 pinMode(S,INPUT);pinMode(F,INPUT);
 pinMode(KEY,INPUT_PULLUP);pinMode(RESET_KEY,INPUT_PULLUP);
 if(STAGE==1){row(0,"GateTimer C");row(1,"0123456789ABCDEF");return;}
 // Hold START during power-up to select two gates.
 automatic=active(KEY);
 if(STAGE==2)return;
 attachInterrupt(digitalPinToInterrupt(S),gateStart,START_BLOCKED==LOW?FALLING:RISING);
 attachInterrupt(digitalPinToInterrupt(KEY),keyStart,FALLING);
 attachInterrupt(digitalPinToInterrupt(F),stopRun,FINISH_BLOCKED==LOW?FALLING:RISING);
}
void loop(){
 if(STAGE==1)return;
 if(STAGE==2){
  char buf[17];
  snprintf(buf,sizeof(buf),"Start %d Finish %d",active(S),active(F));row(0,buf);
  snprintf(buf,sizeof(buf),"Key %d Reset %d",active(KEY),active(RESET_KEY));row(1,buf);
  delay(60);return;
 }
 static uint32_t clearAt=0,drawAt=0;
 static bool held=false;
 static char result[17]="";
 static int last=-1;
 int c=Serial.available()?Serial.read():-1;
 bool down=active(RESET_KEY),cancel=(down&&!held)||c=='r'||c=='R';
 if(down)held=true;
 bool ready=false;
 noInterrupts();
 uint32_t now=micros();
 if(cancel){phase=WAITING;announce=false;result[0]=0;last=-1;clearAt=now;}
 if(phase==WAITING||phase==READY){
  if(!clearInputs()){clearAt=now;phase=WAITING;}
  else if(phase==WAITING&&now-clearAt>=150000UL){held=false;phase=READY;ready=true;}
 }
 if(!automatic&&(c==' '||c=='s'||c=='S'))trigger();
 bool started=announce;announce=false;
 Phase state=phase;
 uint32_t us=state==DONE?elapsed:micros()-began;
 bool timeout=(state==DONE||state==RUNNING)&&us>=60000000UL;
 if(state==DONE||timeout){phase=WAITING;clearAt=micros();}
 interrupts();
 if(cancel)Serial.println("RESET");
 if(ready)Serial.println("READY");
 if(started){Serial.println("START");result[0]=0;drawAt=millis()-100;last=-1;}
 if(state==DONE||timeout){
  if(timeout){strcpy(result,"Timeout");Serial.println("ERR,Timeout");}
  else{
   unsigned long ms=(us+500)/1000;
   snprintf(result,sizeof result,"%lu.%03lu",ms/1000,ms%1000);
   Serial.print("TIME,");Serial.println(result);strcat(result," s");
  }
  last=-1;
 }
 if(last==state&&millis()-drawAt<80)return;
 drawAt=millis();last=state;
 if(state==RUNNING&&!timeout){
  row(0,"RUNNING");char buf[17];unsigned long ms=us/1000;
  snprintf(buf,sizeof buf,"%lu.%03lu s",ms/1000,ms%1000);row(1,buf);
 }else{
  row(0,state==READY?(automatic?"READY  TWO GATES":"READY  MANUAL"):
   active(RESET_KEY)?"Release reset":active(KEY)?"Release start":active(F)?"Clear finish":automatic&&active(S)?"Clear start":"Wait");
  row(1,result[0]?result:automatic?"Start beam":"Button or SPACE");
 }
}

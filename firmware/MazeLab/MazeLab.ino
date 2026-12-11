#include <Arduino.h>
#include <EEPROM.h>

// MazeLab protocol: one ASCII command per line, 115200 baud. STOP always stops motors.
// Upload a sketch with Arduino IDE or Arduino CLI before changing runtime settings.
enum RunMode { STOPPED, FOLLOW, EXPLORE, REPLAY, MOTOR_TEST, FAULT };
enum SensorMode { ANALOG_SENSOR, DIGITAL_SENSOR, RC_SENSOR };
enum Driver { L298N, L293D, TB6612 };
struct Settings {
  uint16_t magic;
  uint8_t version, sensorMode, sensorCount, driver, hand;
  uint8_t sensors[8], leftPwm, leftA, leftB, rightPwm, rightA, rightB, standby;
  uint8_t invertLeft, invertRight, maxPwm, basePwm;
  uint16_t threshold, calMin[8], calMax[8];
  float kp, ki, kd;
  uint16_t checksum;
};
Settings cfg;
Settings pending; bool staging=false;
RunMode mode = STOPPED;
char input[80]; uint8_t inputLen=0;
char route[80]; uint8_t routeLen=0, replayIndex=0;
uint16_t readings[8];
float integral=0, lastError=0; unsigned long lastStep=0, lastTelemetry=0, lostAt=0, finishAt=0, lastJunction=0, motorUntil=0, lastPing=0;
int lastDirection=1;

uint16_t checksum(const Settings &s) { const uint8_t *p=(const uint8_t*)&s; uint16_t v=0xA5C3; for(size_t i=0;i<sizeof(Settings)-2;i++) v=(v<<1) ^ p[i]; return v; }
void defaults() {
  memset(&cfg,0,sizeof(cfg)); cfg.magic=0x4D4C; cfg.version=1; cfg.sensorMode=ANALOG_SENSOR; cfg.sensorCount=3; cfg.driver=L298N;
  cfg.sensors[0]=A0; cfg.sensors[1]=A1; cfg.sensors[2]=A2;
  cfg.leftPwm=5; cfg.leftA=2; cfg.leftB=4; cfg.rightPwm=6; cfg.rightA=7; cfg.rightB=8; cfg.standby=12;
  cfg.maxPwm=180; cfg.basePwm=110; cfg.threshold=500; cfg.kp=0.12f; cfg.ki=0; cfg.kd=0.04f;
  for(byte i=0;i<8;i++){cfg.calMin[i]=0;cfg.calMax[i]=1023;}
}
bool validPins() {
  if(cfg.sensorCount!=3&&cfg.sensorCount!=5&&cfg.sensorCount!=6&&cfg.sensorCount!=8)return false;
  if(cfg.sensorMode>RC_SENSOR||cfg.driver>TB6612||cfg.hand>1)return false;
  if(cfg.sensorMode==ANALOG_SENSOR&&cfg.sensorCount>6)return false;
  if(cfg.sensorMode==RC_SENSOR&&cfg.sensorCount>6)return false;
  if(cfg.leftPwm!=3&&cfg.leftPwm!=5&&cfg.leftPwm!=6&&cfg.leftPwm!=9&&cfg.leftPwm!=10&&cfg.leftPwm!=11)return false;
  if(cfg.rightPwm!=3&&cfg.rightPwm!=5&&cfg.rightPwm!=6&&cfg.rightPwm!=9&&cfg.rightPwm!=10&&cfg.rightPwm!=11)return false;
  uint8_t p[15]; byte n=0;
  for(byte i=0;i<cfg.sensorCount;i++){if(cfg.sensorMode==ANALOG_SENSOR&&(cfg.sensors[i]<A0||cfg.sensors[i]>A5))return false;p[n++]=cfg.sensors[i];}
  p[n++]=cfg.leftPwm;p[n++]=cfg.leftA;p[n++]=cfg.leftB;p[n++]=cfg.rightPwm;p[n++]=cfg.rightA;p[n++]=cfg.rightB;
  if(cfg.driver==TB6612)p[n++]=cfg.standby;
  for(byte i=0;i<n;i++){if(p[i]<2||p[i]>A5||p[i]==13)return false;for(byte j=0;j<i;j++)if(p[i]==p[j])return false;}
  return cfg.maxPwm>0&&cfg.basePwm<=cfg.maxPwm&&cfg.threshold<=1000&&isfinite(cfg.kp)&&isfinite(cfg.ki)&&isfinite(cfg.kd)&&cfg.kp>=0&&cfg.ki>=0&&cfg.kd>=0;
}
void stopMotors(){analogWrite(cfg.leftPwm,0);analogWrite(cfg.rightPwm,0);digitalWrite(cfg.leftA,LOW);digitalWrite(cfg.leftB,LOW);digitalWrite(cfg.rightA,LOW);digitalWrite(cfg.rightB,LOW);if(cfg.driver==TB6612)digitalWrite(cfg.standby,LOW);}
void configurePins(){for(byte i=0;i<cfg.sensorCount;i++)pinMode(cfg.sensors[i],cfg.sensorMode==DIGITAL_SENSOR?INPUT:INPUT);pinMode(cfg.leftPwm,OUTPUT);pinMode(cfg.rightPwm,OUTPUT);pinMode(cfg.leftA,OUTPUT);pinMode(cfg.leftB,OUTPUT);pinMode(cfg.rightA,OUTPUT);pinMode(cfg.rightB,OUTPUT);if(cfg.driver==TB6612)pinMode(cfg.standby,OUTPUT);stopMotors();}
void motor(bool left,int speed){speed=constrain(speed,-(int)cfg.maxPwm,(int)cfg.maxPwm);if(left&&cfg.invertLeft)speed=-speed;if(!left&&cfg.invertRight)speed=-speed;uint8_t a=left?cfg.leftA:cfg.rightA,b=left?cfg.leftB:cfg.rightB,p=left?cfg.leftPwm:cfg.rightPwm;digitalWrite(a,speed>0?HIGH:LOW);digitalWrite(b,speed<0?HIGH:LOW);if(cfg.driver==TB6612)digitalWrite(cfg.standby,HIGH);analogWrite(p,abs(speed));}
void drive(int left,int right){motor(true,left);motor(false,right);}
uint16_t rawSensor(byte i){byte p=cfg.sensors[i];if(cfg.sensorMode==ANALOG_SENSOR)return analogRead(p);if(cfg.sensorMode==DIGITAL_SENSOR)return digitalRead(p)?1023:0;pinMode(p,OUTPUT);digitalWrite(p,HIGH);delayMicroseconds(10);pinMode(p,INPUT);unsigned long start=micros();while(digitalRead(p)&&micros()-start<2500UL){}return (uint16_t)(min(micros()-start,2500UL)*1023UL/2500UL);}
void readSensors(){for(byte i=0;i<cfg.sensorCount;i++){uint16_t raw=rawSensor(i),lo=cfg.calMin[i],hi=cfg.calMax[i];if(hi<=lo+10){readings[i]=0;continue;}readings[i]=constrain((long)(raw-lo)*1000L/(hi-lo),0L,1000L);}}
void save(){cfg.checksum=checksum(cfg);EEPROM.put(0,cfg);Serial.println(F("OK SAVED"));}
void load(){EEPROM.get(0,cfg);if(cfg.magic!=0x4D4C||cfg.version!=1||cfg.checksum!=checksum(cfg)||!validPins())defaults();byte n=EEPROM.read(sizeof(Settings));if(n<sizeof(route)){bool good=true;for(byte i=0;i<n;i++){char t=EEPROM.read(sizeof(Settings)+1+i);if(t!='L'&&t!='R'&&t!='S'&&t!='B')good=false;route[i]=t;}if(good){routeLen=n;route[n]=0;}}}
void saveRoute(){EEPROM.update(sizeof(Settings),routeLen);for(byte i=0;i<routeLen;i++)EEPROM.update(sizeof(Settings)+1+i,route[i]);}
int angle(char t){return t=='L'?270:t=='R'?90:t=='B'?180:0;}
char turnAt(int a){a=(a+360)%360;return a==90?'R':a==180?'B':a==270?'L':'S';}
void remember(char t){if(routeLen>=sizeof(route)-1){mode=FAULT;stopMotors();Serial.println(F("FAULT ROUTE_FULL"));return;}route[routeLen++]=t;route[routeLen]=0;while(routeLen>=3&&route[routeLen-2]=='B'){char x=turnAt(angle(route[routeLen-3])+angle(route[routeLen-2])+angle(route[routeLen-1]));routeLen-=3;route[routeLen++]=x;route[routeLen]=0;}}
void chooseTurn(char t){remember(t);if(mode==FAULT)return;Serial.print(F("TURN "));Serial.println(t);int s=cfg.basePwm; if(t=='L')drive(-s,s);else if(t=='R')drive(s,-s);else if(t=='B')drive(-s,s);else drive(s,s);delay(t=='B'?430:t=='S'?110:230);stopMotors();lastJunction=millis();}
void stepRobot(){readSensors();long weighted=0,total=0;byte active=0;for(byte i=0;i<cfg.sensorCount;i++){weighted+=(long)readings[i]*(2*i-(cfg.sensorCount-1))*500L;total+=readings[i];if(readings[i]>=cfg.threshold)active++;}
  if(active==cfg.sensorCount){if(!finishAt)finishAt=millis();if(millis()-finishAt>500){stopMotors();mode=STOPPED;saveRoute();Serial.println(F("FINISH"));return;}}else finishAt=0;
  bool left=readings[0]>=cfg.threshold,right=readings[cfg.sensorCount-1]>=cfg.threshold;
  if(mode==EXPLORE&&millis()-lastJunction>400&&(left||right)&&active>=2){char t=cfg.hand==0?(left?'L':right?'S':'S'):(right?'R':left?'S':'S');chooseTurn(t);return;}
  if(mode==REPLAY&&millis()-lastJunction>400&&(left||right)&&active>=2&&replayIndex<routeLen){char t=route[replayIndex++];Serial.print(F("REPLAY "));Serial.println(t);int s=cfg.basePwm;drive(t=='L'?-s:s,t=='R'?-s:s);delay(t=='B'?430:t=='S'?110:230);stopMotors();lastJunction=millis();return;}
  if(total==0){if(!lostAt)lostAt=millis();if(mode==EXPLORE&&millis()-lostAt>180){chooseTurn('B');lostAt=0;return;}if(millis()-lostAt>1500){stopMotors();mode=FAULT;Serial.println(F("FAULT LINE_LOST"));return;}int s=cfg.basePwm/2;drive(-lastDirection*s,lastDirection*s);return;}
  lostAt=0;float error=(float)weighted/total;lastDirection=error<0?-1:1;unsigned long now=millis();float dt=max(0.001f,(now-lastStep)/1000.0f);lastStep=now;integral=constrain(integral+error*dt,-1000.0f,1000.0f);float correction=cfg.kp*error+cfg.ki*integral+cfg.kd*(error-lastError)/dt;lastError=error;drive((int)(cfg.basePwm+correction),(int)(cfg.basePwm-correction));}
void telemetry(){if(millis()-lastTelemetry<100)return;lastTelemetry=millis();Serial.print(F("DATA "));Serial.print(mode);Serial.print(' ');for(byte i=0;i<cfg.sensorCount;i++){if(i)Serial.print(',');Serial.print(readings[i]);}Serial.print(' ');Serial.println(route);}
bool setValue(Settings &s,char *key,char *value){long n=atol(value);if(!strcmp(key,"base"))s.basePwm=n;else if(!strcmp(key,"max"))s.maxPwm=n;else if(!strcmp(key,"threshold"))s.threshold=n;else if(!strcmp(key,"kp"))s.kp=atof(value);else if(!strcmp(key,"ki"))s.ki=atof(value);else if(!strcmp(key,"kd"))s.kd=atof(value);else if(!strcmp(key,"hand"))s.hand=n;else if(!strcmp(key,"mode"))s.sensorMode=n;else if(!strcmp(key,"driver"))s.driver=n;else if(!strcmp(key,"count"))s.sensorCount=n;else if(!strcmp(key,"invertLeft"))s.invertLeft=n;else if(!strcmp(key,"invertRight"))s.invertRight=n;else if(!strcmp(key,"leftPwm"))s.leftPwm=n;else if(!strcmp(key,"leftA"))s.leftA=n;else if(!strcmp(key,"leftB"))s.leftB=n;else if(!strcmp(key,"rightPwm"))s.rightPwm=n;else if(!strcmp(key,"rightA"))s.rightA=n;else if(!strcmp(key,"rightB"))s.rightB=n;else if(!strcmp(key,"standby"))s.standby=n;else if(!strncmp(key,"sensor",6)&&key[6]>='0'&&key[6]<='7'&&!key[7])s.sensors[key[6]-'0']=n;else return false;return true;}
void command(char *line){if(!strcmp(line,"PING")){lastPing=millis();return;}if(!strcmp(line,"STOP")){mode=STOPPED;stopMotors();Serial.println(F("OK STOP"));return;}if(!strcmp(line,"STATUS")){Serial.print(F("STATUS "));Serial.println(mode);return;}if(!strcmp(line,"BEGIN")){stopMotors();mode=STOPPED;pending=cfg;staging=true;Serial.println(F("OK BEGIN"));return;}if(!strcmp(line,"ABORT")){staging=false;Serial.println(F("OK ABORT"));return;}if(!strcmp(line,"COMMIT")){if(!staging){Serial.println(F("ERR NO_BEGIN"));return;}Settings old=cfg;cfg=pending;if(!validPins()){cfg=old;staging=false;Serial.println(F("ERR CONFIG"));return;}staging=false;configurePins();Serial.println(F("OK COMMIT"));return;}if(!strcmp(line,"SAVE")){if(validPins())save();else Serial.println(F("ERR CONFIG"));return;}if(!strcmp(line,"RESET")){stopMotors();defaults();configurePins();save();Serial.println(F("OK RESET"));return;}if(!strcmp(line,"CAL")){stopMotors();mode=STOPPED;for(byte i=0;i<cfg.sensorCount;i++){cfg.calMin[i]=1023;cfg.calMax[i]=0;}unsigned long until=millis()+5000;while(millis()<until){for(byte i=0;i<cfg.sensorCount;i++){uint16_t v=rawSensor(i);cfg.calMin[i]=min(cfg.calMin[i],v);cfg.calMax[i]=max(cfg.calMax[i],v);}}Serial.println(F("OK CAL"));return;}if(!strcmp(line,"FOLLOW")||!strcmp(line,"EXPLORE")||!strcmp(line,"REPLAY")){if(!validPins()){Serial.println(F("ERR CONFIG"));return;}if(!strcmp(line,"REPLAY")&&!routeLen){Serial.println(F("ERR NO_ROUTE"));return;}if(!strcmp(line,"EXPLORE")){routeLen=0;route[0]=0;}integral=lastError=0;lostAt=0;replayIndex=0;lastPing=millis();mode=!strcmp(line,"FOLLOW")?FOLLOW:!strcmp(line,"EXPLORE")?EXPLORE:REPLAY;Serial.println(F("OK RUN"));return;}if(!strncmp(line,"MOTOR ",6)){int l,r;if(sscanf(line+6,"%d %d",&l,&r)==2){mode=MOTOR_TEST;drive(l,r);motorUntil=millis()+500;Serial.println(F("OK MOTOR"));}else Serial.println(F("ERR MOTOR"));return;}if(!strncmp(line,"SET ",4)){char *eq=strchr(line+4,'=');if(!eq){Serial.println(F("ERR SET"));return;}*eq=0;if(staging){if(!setValue(pending,line+4,eq+1)){Serial.println(F("ERR SET"));return;}}else{Settings old=cfg;if(!setValue(cfg,line+4,eq+1)||!validPins()){cfg=old;Serial.println(F("ERR CONFIG"));return;}stopMotors();mode=STOPPED;configurePins();}Serial.println(F("OK SET"));return;}if(!strcmp(line,"ROUTE")){Serial.print(F("ROUTE "));Serial.println(route);return;}Serial.println(F("ERR COMMAND"));}
void setup(){Serial.begin(115200);load();configurePins();pinMode(13,OUTPUT);Serial.println(F("MAZELAB 1"));}
void loop(){while(Serial.available()){char ch=Serial.read();if(ch=='\n'||ch=='\r'){if(inputLen){input[inputLen]=0;command(input);inputLen=0;}}else if(inputLen<sizeof(input)-1)input[inputLen++]=ch;else{inputLen=0;stopMotors();mode=FAULT;Serial.println(F("FAULT INPUT_OVERFLOW"));}}if(mode==MOTOR_TEST&&millis()>motorUntil){stopMotors();mode=STOPPED;}if((mode==FOLLOW||mode==EXPLORE||mode==REPLAY)&&millis()-lastPing>2000){stopMotors();mode=FAULT;Serial.println(F("FAULT LINK_TIMEOUT"));}if((mode==FOLLOW||mode==EXPLORE||mode==REPLAY)&&millis()-lastStep>=20)stepRobot();telemetry();}

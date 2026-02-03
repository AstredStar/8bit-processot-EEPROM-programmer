#define SHIFT_DATA 13
#define SHIFT_CLK 3
#define SHIFT_LATCH 4
#define EEPROM_D0 5
#define EEPROM_D7 12
#define WRITE_EN 2
#define MEMSIZE 2048


#define BASE 0b0101111110100111
#define HLT 0b1000000000000000
#define MRI 0b0100000000000000
#define MI  0b0010000000000000
#define MO  0b0001000000000000
#define II  0b0000100000000000
#define IO  0b0000010000000000
#define AI  0b0000001000000000
#define AO  0b0000000100000000
#define EO  0b0000000010000000
#define SE  0b0000000001000000 
#define BI  0b0000000000100000
#define DI  0b0000000000010000
#define CE  0b0000000000001000
#define CO  0b0000000000000100
#define J   0b0000000000000010
#define FI  0b0000000000000001

#define SETBIT 0b00010000000

struct ONZflags {
    bool carry;
    bool neg;
    bool zero;
};

uint16_t MICINST[] = {HLT,MRI,MI,MO,II,IO,AI,AO,EO,SE,BI,DI,CE,CO,J,FI};

int disp_nums[] = {0x3f,0x0c,0x5b,0x5e,0x6c,0x76,0x77,0x1c,0x7f,0x7e,0x00,0x40};


void setAddress(int address, bool outputEnable){

  int firstByte = ((address>>8) & 0b01111111) + (outputEnable ? 0b0 : 0b10000000);
  int secondByte = address&0b11111111;

  shiftOut(SHIFT_DATA,SHIFT_CLK,MSBFIRST,firstByte);
  shiftOut(SHIFT_DATA,SHIFT_CLK,MSBFIRST,secondByte);

  digitalWrite(SHIFT_LATCH, LOW);
  digitalWrite(SHIFT_LATCH, HIGH);
  digitalWrite(SHIFT_LATCH, LOW);
}

byte readEEPROM(int address){
  for (int pin = EEPROM_D0; pin <= EEPROM_D7; pin += 1) {
    pinMode(pin, INPUT);
  }
  setAddress(address,true);
  byte data = 0;
  for (int pin = EEPROM_D7; pin >= EEPROM_D0; pin--){
    data = (data << 1) + digitalRead(pin);
  }
  return data;
}

void printContents() {
  for (int base = 0; base < MEMSIZE; base += 16) {
    byte data[16];
    for (int offset = 0; offset <= 15; offset += 1) {
      data[offset] = readEEPROM(base + offset);
    }

    char buf[80];
    sprintf(buf, "%03x:  %02x %02x %02x %02x %02x %02x %02x %02x   %02x %02x %02x %02x %02x %02x %02x %02x",
            base, data[0], data[1], data[2], data[3], data[4], data[5], data[6], data[7],
            data[8], data[9], data[10], data[11], data[12], data[13], data[14], data[15]);

    Serial.println(buf);
  }
}

void printloc(int address){
  char buf[10];
  sprintf(buf,"%02x",readEEPROM(address));
  Serial.println(buf);
}

void writeEEPROM(int address, byte data){
  setAddress(address, /*outputEnable*/ false);
  for (int pin = EEPROM_D0; pin <= EEPROM_D7; pin += 1) {
    pinMode(pin, OUTPUT);
  }
  for (int pin = EEPROM_D0; pin <= EEPROM_D7; pin += 1) {
    digitalWrite(pin, data & 1);
    data = data >> 1;
  }
  digitalWrite(WRITE_EN, LOW);
  delayMicroseconds(1);
  digitalWrite(WRITE_EN, HIGH);
  delay(12);

}

void numerateEEPROM(){
  int d[] = {0x000,0x100,0x200,0x300};
  int num;
  int disp;
  int address;

  for (int i=0;i<256;i++){
    num = i;

    for (int k=0;k<3;k++){
      address = i+d[k];
      disp = disp_nums[num%10];
      writeEEPROM(address,disp);
      num/=10;
    }
    address = i+d[3];
    disp = disp_nums[10];
    writeEEPROM(address,disp);
  }


  d[0] = 0x400;
  d[1] = 0x500;
  d[2] = 0x600;
  d[3] = 0x700;

  for (int i=0;i<128;i++){
    num = i;

    for (int k=0;k<3;k++){
      address = i+d[k];
      disp = disp_nums[num%10];
      writeEEPROM(address,disp);
      num/=10;
    }
    address = i+d[3];
    disp = disp_nums[10];
    writeEEPROM(address,disp);
  }

  for (int i=128;i<256;i++){
    num = 256-i;
    for (int k=0;k<3;k++){
      address = i+d[k];
      disp = disp_nums[num%10];
      writeEEPROM(address,disp);
      num/=10;
    }
    address = i+d[3];
    disp = disp_nums[11];
    writeEEPROM(address,disp);
  }

  return;
}

void test_microinstructions(){
  for (int i = 0; i<16 ; i++){
    writeEEPROM( i*8, (BASE^MICINST[i])>>8);
    writeEEPROM( i*8+128, (BASE^MICINST[i]));
  }
}

void overwrite_intruction(int address, uint16_t micros[8]){
  for(int i=0; i<8;i++){
    writeEEPROM( address+i, (micros[i])>>8);
    writeEEPROM( address+i+128, (micros[i]));
  }
  return;
}
void encode_intruction(int address, uint16_t micros[8]){
  int a;
  byte m;
  for(int i=0; i<8;i++){
    a = address+i;
    m = (micros[i])>>8;
    if (readEEPROM(a)!=m) {writeEEPROM(a,m);}

    a = address+i+128;
    m = (micros[i]);
    if (readEEPROM(a)!=m) {writeEEPROM(a,m);}
  }
  return;
}

ONZflags get_flags(int address){
  ONZflags flags;
  flags.carry   = (address&0b10000000000) == 0b10000000000;
  flags.neg  = (address&0b01000000000) == 0b01000000000;
  flags.zero = (address&0b00100000000) == 0b00100000000;

  return flags;
}

int get_instruction(int address){
  int instruction = (address&0b00001111000)>>3;
  return instruction;
}

void NOP(uint16_t buff[8],ONZflags flags){  //No operation
  buff[0] = BASE^ CO^MRI;
  buff[1] = BASE^ MO^II^CE;
  buff[2] = BASE;
  buff[3] = BASE;
  buff[4] = BASE;
  buff[5] = BASE;
  buff[6] = BASE;
  buff[7] = BASE;
  return;
}
void LDA(uint16_t buff[8],ONZflags flags){  //Load into regA
  buff[0] = BASE^ CO^MRI;
  buff[1] = BASE^ MO^II^CE;
  buff[2] = BASE^ IO^MRI;
  buff[3] = BASE^ MO^AI;
  buff[4] = BASE^ SE^FI;
  buff[5] = BASE;
  buff[6] = BASE;
  buff[7] = BASE;
  return;
}
void LDB(uint16_t buff[8],ONZflags flags){  //Load into regB
  buff[0] = BASE^ CO^MRI;
  buff[1] = BASE^ MO^II^CE;
  buff[2] = BASE^ IO^MRI;
  buff[3] = BASE^ MO^BI;
  buff[4] = BASE^ SE^FI;
  buff[5] = BASE;
  buff[6] = BASE;
  buff[7] = BASE;
  return;
}
void LDAI(uint16_t buff[8],ONZflags flags){ //Load 4bits into regA
  buff[0] = BASE^ CO^MRI;
  buff[1] = BASE^ MO^II^CE;
  buff[2] = BASE^ IO^AI;
  buff[3] = BASE^ SE^FI;
  buff[4] = BASE;
  buff[5] = BASE;
  buff[6] = BASE;
  buff[7] = BASE;
  return;
}
void LDBI(uint16_t buff[8],ONZflags flags){ //Load 4bits into regB
  buff[0] = BASE^ CO^MRI;
  buff[1] = BASE^ MO^II^CE;
  buff[2] = BASE^ IO^BI;
  buff[3] = BASE^ SE^FI;
  buff[4] = BASE;
  buff[5] = BASE;
  buff[6] = BASE;
  buff[7] = BASE;
  return;
}
void STA(uint16_t buff[8],ONZflags flags){  //Store regA
  buff[0] = BASE^ CO^MRI;
  buff[1] = BASE^ MO^II^CE;
  buff[2] = BASE^ IO^MRI;
  buff[3] = BASE^ AO^MI;
  buff[4] = BASE;
  buff[5] = BASE;
  buff[6] = BASE;
  buff[7] = BASE;
  return;
}
void ADD(uint16_t buff[8],ONZflags flags){  //Add to regA
  buff[0] = BASE^ CO^MRI;
  buff[1] = BASE^ MO^II^CE;
  buff[2] = BASE^ IO^MRI;
  buff[3] = BASE^ MO^BI;
  buff[4] = BASE^ EO^AI^FI;
  buff[5] = BASE;
  buff[6] = BASE;
  buff[7] = BASE;
  return;
}
void SUB(uint16_t buff[8],ONZflags flags){  //Subtract from regA
  buff[0] = BASE^ CO^MRI;
  buff[1] = BASE^ MO^II^CE;
  buff[2] = BASE^ IO^MRI;
  buff[3] = BASE^ MO^BI;
  buff[4] = BASE^ EO^AI^SE^FI;
  buff[5] = BASE;
  buff[6] = BASE;
  buff[7] = BASE;
  return;
}
void SUM(uint16_t buff[8],ONZflags flags){  //Sum and store to memory
  buff[0] = BASE^ CO^MRI;
  buff[1] = BASE^ MO^II^CE;
  buff[2] = BASE^ CO^MRI;       //Process the next instruction as a number.
  buff[3] = BASE^ MO^BI^CE;
  buff[4] = BASE^ IO^MRI;
  buff[5] = BASE^ MO^AI;
  buff[6] = BASE^ EO^MI^FI;     //Store sum into the given adress. Register A in not updated.
  buff[7] = BASE;
  return;
}
void JMP(uint16_t buff[8],ONZflags flags){  //Jump execution to address
  buff[0] = BASE^ CO^MRI;
  buff[1] = BASE^ MO^II^CE;
  buff[2] = BASE^ IO^J;
  buff[3] = BASE;
  buff[4] = BASE;
  buff[5] = BASE;
  buff[6] = BASE;
  buff[7] = BASE;
  return;
}
void JC(uint16_t buff[8],ONZflags flags){   //Jump if carry flag is set
  buff[0] = BASE^ CO^MRI;
  buff[1] = BASE^ MO^II^CE;
  if(flags.carry){buff[2] = BASE^ IO^J;}else{buff[2] = BASE;}
  buff[3] = BASE;
  buff[4] = BASE;
  buff[5] = BASE;
  buff[6] = BASE;
  buff[7] = BASE;
  return;
}
void JN(uint16_t buff[8],ONZflags flags){   //Jump if negative flag is set
  buff[0] = BASE^ CO^MRI;
  buff[1] = BASE^ MO^II^CE;
  if(flags.neg){buff[2] = BASE^ IO^J;}else{buff[2] = BASE;}
  buff[3] = BASE;
  buff[4] = BASE;
  buff[5] = BASE;
  buff[6] = BASE;
  buff[7] = BASE;
  return;
}
void JZ(uint16_t buff[8],ONZflags flags){   //Jump if zero flag is set
  buff[0] = BASE^ CO^MRI;
  buff[1] = BASE^ MO^II^CE;
  if(flags.zero){buff[2] = BASE^ IO^J;}else{buff[2] = BASE;}
  buff[3] = BASE;
  buff[4] = BASE;
  buff[5] = BASE;
  buff[6] = BASE;
  buff[7] = BASE;
  return;
}
void LOOP(uint16_t buff[8],ONZflags flags){ //Jump execution i times
  buff[0] = BASE^ CO^MRI;
  buff[1] = BASE^ MO^II^CE;
  buff[2] = BASE^ CO^MRI^BI;    //We have to use the counter and regB to eventually decrement i
  buff[3] = BASE^ MO^AI^CE;     //Next would be instruction holds i
  buff[4] = BASE^ EO^AI;       
  buff[5] = BASE^ CO^BI;        
  buff[6] = BASE^ EO^MI^SE^FI;  //i-- is stored. regA does not get decremented.
                                //EO^MI^AI wont work since memory listens for too long. It will store (A-2*B) into memory.
  if(flags.zero){buff[7] = BASE;} else{buff[7] = BASE^ IO^J;}
  return;
}
void COPY(uint16_t buff[8],ONZflags flags){ //Load into regA AND copy elsewhere into memory
  buff[0] = BASE^ CO^MRI;
  buff[1] = BASE^ MO^II^CE;
  buff[2] = BASE^ CO^MRI;       //Process the next instruction as a number. 
  buff[3] = BASE^ MO^AI^CE;
  buff[4] = BASE^ IO^MRI;
  buff[5] = BASE^ AO^MI;
  buff[6] = BASE;
  buff[7] = BASE;
  return;
}
void OUT(uint16_t buff[8],ONZflags flags){  //Send to display from meory
  buff[0] = BASE^ CO^MRI;
  buff[1] = BASE^ MO^II^CE;
  buff[2] = BASE^ IO^MRI;
  buff[3] = BASE^ MO^DI;
  buff[4] = BASE;
  buff[5] = BASE;
  buff[6] = BASE;
  buff[7] = BASE;
  return;
}
void OUTA(uint16_t buff[8],ONZflags flags){ //Send regA to display
  buff[0] = BASE^ CO^MRI;
  buff[1] = BASE^ MO^II^CE;
  buff[2] = BASE^ AO^DI;
  buff[3] = BASE;
  buff[4] = BASE;
  buff[5] = BASE;
  buff[6] = BASE;
  buff[7] = BASE;
  return;
}
void HALT(uint16_t buff[8],ONZflags flags){ //Halt execution
  buff[0] = BASE^ CO^MRI;
  buff[1] = BASE^ MO^II^CE;
  buff[2] = BASE^ HLT;
  buff[3] = BASE;
  buff[4] = BASE;
  buff[5] = BASE;
  buff[6] = BASE;
  buff[7] = BASE;
  return;
}

typedef void (*InstructionSet)(uint16_t[8],ONZflags);

InstructionSet instructions[16]{
  &NOP,  &LDA,  &LDB,  &STA,
  &ADD,  &SUB,  &SUM,  &JMP,
  &JC ,  &JN , &JZ ,  &LOOP,
  &COPY, &OUT,  &OUTA, &HALT
};

void write_EEPROM_instructions(){
  uint16_t buff[8];
  ONZflags flags;
  int inst;
  for(int i = 0; i<2048; i+=8){
    if((i&SETBIT)==SETBIT){continue;}
    flags = get_flags(i);
    inst = get_instruction(i);
    instructions[inst](buff,flags);
    encode_intruction(i,buff);
    
  }
  return;
}

void setup() {
  // put your setup code here, to run once:
  digitalWrite(WRITE_EN, HIGH); pinMode(WRITE_EN, OUTPUT);
  digitalWrite(SHIFT_DATA, LOW); pinMode(SHIFT_DATA, OUTPUT);
  digitalWrite(SHIFT_CLK, LOW); pinMode(SHIFT_CLK, OUTPUT);
  digitalWrite(SHIFT_LATCH, LOW); pinMode(SHIFT_LATCH, OUTPUT);
  delayMicroseconds(10);
  
  Serial.begin(9600);

  Serial.println("starting");
  
  write_EEPROM_instructions();

  //printContents();

  Serial.println("done");
}

void loop() {
  // put your main code here, to run repeatedly:

}

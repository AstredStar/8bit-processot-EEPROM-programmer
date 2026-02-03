#define SHIFT_DATA 13
#define SHIFT_CLK 3
#define SHIFT_LATCH 4
#define EEPROM_D0 5
#define EEPROM_D7 12
#define WRITE_EN 2
#define MAX_ADDR 2^11-1

int disp_nums[] = {0x3f,0x0c,0x5b,0x5e,0x6c,0x76,0x77,0x1c,0x7f,0x7e,0x00,0x40};

void setAddress(int adress, bool outputEnable){

  int firstByte = ((adress>>8) & 0b01111111) + (outputEnable ? 0b0 : 0b10000000);
  int secondByte = adress&0b11111111;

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
  for (int base = 0; base <= 255; base += 16) {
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

void printloc(int adress){
  char buf[10];
  sprintf(buf,"%02x",readEEPROM(adress));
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

void temp(){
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

}

void setup() {
  // put your setup code here, to run once:
  digitalWrite(WRITE_EN, HIGH); pinMode(WRITE_EN, OUTPUT);
  digitalWrite(SHIFT_DATA, LOW); pinMode(SHIFT_DATA, OUTPUT);
  digitalWrite(SHIFT_CLK, LOW); pinMode(SHIFT_CLK, OUTPUT);
  digitalWrite(SHIFT_LATCH, LOW); pinMode(SHIFT_LATCH, OUTPUT);
  delayMicroseconds(10);
  
  Serial.begin(9600);

  numerateEEPROM();

  Serial.print("done");
}

void loop() {
  // put your main code here, to run repeatedly:

}

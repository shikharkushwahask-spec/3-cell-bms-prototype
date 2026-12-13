#include <LiquidCrystal_I2C.h>

// Initialize I2C LCD object (address 0x20, 16x2)
LiquidCrystal_I2C lcd(0x20, 16, 2);

//Initalizing the required variables
float batteryVolt1[5]={0.0},batteryVolt2[5]={0.0},batteryVolt3[5]={0.0},batteryTemp[5]={0.0};
int count = 0;
float cellVoltMed1=0.0,cellVoltMed2=0.0,cellVoltMed3=0.0;
float clrVolt = 0.0,clrTemp=0.0;
bool criticalFault = false;
bool imbalanceWarn = false;

//Defining log struct named FaultPoint 

struct FaultPoint {
  String errTag;       
  float volt;
  float temp;
  unsigned long timeSec;
};


FaultPoint logs[5];
int totalLogged = 0;


//function to sort the n(here 5) spiked readings and then find clear reading by taking the median
float sortThenMedian(float a[],int n){
    float temp;
    for(int i = 0;i<n-1;i++){
        for(int j = i;j<n;j++){
            if(a[i]>a[j]){
                temp = a[i];
                a[i] = a[j];
                a[j] = temp;
            }
        }
    }
  if(n%2==0) return (a[(n/2)-1]+a[n/2])/2.0;
  else return (a[n/2]);
}

//function to convert the cell voltage readings from the sensors and imitate the spikes or errors in readings
float batteryVoltWithError(int potRaw,int count){
	float batteryVoltage = potRaw * (5.0 / 1023.0);
  //error spikes
  if (random(0, 5) == count){
    batteryVoltage += random(-20, 21) / 10.0; // Inject simulated +/- 2.0V noise spike
  }
  return batteryVoltage;
}




//initalizng the pins and lcd screen
void setup() {
  lcd.init();
  lcd.backlight();
  pinMode(2,OUTPUT);
  pinMode(3,OUTPUT);
  pinMode(4, OUTPUT);
  digitalWrite(4, HIGH);
  pinMode(7,INPUT_PULLUP);
}


void loop() {
  //taking raw readings from three potentiometers imitating the voltage of each individual cell
  int potRaw1 = analogRead(A0);
  int potRaw2 = analogRead(A1);
  int potRaw3 = analogRead(A2);
  
  //recording the actual readings with error inside the relevant array
  batteryVolt1[count] = batteryVoltWithError(potRaw1,count);
  batteryVolt2[count] = batteryVoltWithError(potRaw2,count);
  batteryVolt3[count] = batteryVoltWithError(potRaw3,count);
  
  //defining the battery equivalent volt
  float eqVolt = batteryVolt1[count]+batteryVolt2[count]+batteryVolt3[count];
  
  //taking cell temperature reading by imitation via a controllable temperature sensor
  int tempRaw = analogRead(A3);
  float tempVoltage = tempRaw * (5.0 / 1023.0);
  float tempC = (tempVoltage - 0.5) * 100.0;
  
  //error spikes in temperature
  if (random(0, 5) == count){
   tempC += random(-20, 21)*0.1; // Inject simulated +/- 2.0C noise spike
  }
  batteryTemp[count] = tempC;
  
  
  //code to display the equivalent spiked voltage and temperature reading at an instant 
  lcd.setCursor(0,0);
  lcd.print("Batt: ");
  lcd.print(eqVolt);
  lcd.print("V         ");
  
  lcd.setCursor(0,1);
  lcd.print("Temp: ");
  lcd.print(tempC);
  lcd.print(" C       ");
  
  //delay of 0.5 second before executing next sections of code
  delay(500);
  //readings count to say some amount of readings are taken for this prototype it is 5 it's maximum value
  count++;
  
  //mechanism for displaying clear voltage and temperature readings and the detection of any irregularity or fault
  if(count==5){
  count = 0;
    
    //find the clear readings of individual cell and adding them to find the equivalent voltage and also clear temperature of imitated cell
    cellVoltMed1 = sortThenMedian(batteryVolt1,5);
    cellVoltMed2 = sortThenMedian(batteryVolt2,5);
    cellVoltMed3 = sortThenMedian(batteryVolt3,5);
    clrVolt = cellVoltMed1 + cellVoltMed2 + cellVoltMed3;
    clrTemp = sortThenMedian(batteryTemp,5);
    float minCellVolt = min(cellVoltMed1,min(cellVoltMed2,cellVoltMed3));
    float maxCellVolt = max(cellVoltMed1,max(cellVoltMed2,cellVoltMed3));
    // defining variable cellImbalance to check imbalance found by difference of max clear voltage - min clear voltage of the cells
    float cellImbalance = maxCellVolt - minCellVolt;
    
    //checking if cellImbalance is exceeding the required value (here 0.50V)
    if (cellImbalance > 0.50 ) imbalanceWarn = true;
    else if (cellImbalance < 0.45) imbalanceWarn = false;
    
    //checking for critical faults like if some cell is overcharged or undercharged or high cell temperature also we are not turning off the alarm just after the issue is resolve as for example if temperature was high it cooled down and just it reached the safe range it began increasing again which is bad so we give a buffer till which the fault remains active 
    if (minCellVolt < 3 || maxCellVolt > 4.2 || clrTemp < 0.0 || clrTemp > 45.0) criticalFault = true;
    else if (minCellVolt > 3.05 && maxCellVolt < 4.15 && clrTemp >= 1.0 && clrTemp <= 44.0) criticalFault = false;
    
    //relay spdt mechanism to cut the power so that the device connected should not get damaged and make the green led turn off which will turn on when fault is resolved   
    if(criticalFault) digitalWrite(4, LOW);
    else digitalWrite(4, HIGH);
  
    //red led and buzzer turns on if there is some fault be it critical or imbalance
    if(imbalanceWarn||criticalFault){
    	digitalWrite(2,HIGH);
      	tone(3,400);
        for (int i = 4;i>0;i--){
          logs[i] = logs[i-1];
        }
        //mechanism to store the fault stats in the logs struct
        String currentTag = "";

        if (maxCellVolt > 4.20)   currentTag += "OV ";  // Over-Voltage
        if (minCellVolt < 3.00)   currentTag += "UV ";  // Under-Voltage
        if (clrTemp > 45.0)       currentTag += "OT ";  // Over-Temperature
        if (clrTemp < 0.0)        currentTag += "UT ";  // Under-Temperature
        if (cellImbalance > 0.50) currentTag += "IMB";  // Cell Imbalance

        logs[0].errTag = currentTag;
      	logs[0].volt = clrVolt;
      	logs[0].temp = clrTemp;
      	logs[0].timeSec = millis() / 1000;
        
      	if(totalLogged<5)totalLogged++;
    }
    else{
      	//if not any fault then no red led turns on and buzzer also remains off as well if things get normal turn off the buzzer and red led
    	digitalWrite(2,LOW);
        noTone(3);
    }
    
        
    
    //the code to display on lcd screen the clear readings after 5 readings are taken 
    lcd.setCursor(0,0);
  	lcd.print("AvgV: ");
  	lcd.print(clrVolt);
  	lcd.print("V    ");
  
  	lcd.setCursor(0,1);
  	lcd.print("AvgT: ");
  	lcd.print(clrTemp);
  	lcd.print(" C  ");
    delay(1500);
  }
  
  //code to run when we press the pushbutton to display the last 5 faults noted 
  //note: it is assumed that the maximum time you will run the simulation is not more than 999s as it will cause lcd screen overflow which will distort the data
  while(digitalRead(7)==LOW){
    if(totalLogged==0){
      lcd.setCursor(0,0);
      lcd.print("No Error Noted. ");
      lcd.setCursor(0,1);
      lcd.print("Status -> Normal");
    }  
    else{
      for(int i = 0;i < totalLogged;i++){
        //this if condition to check if are not holding the pushbutton anymore as not want to see the error logs anymore and move out of the loop
        if (digitalRead(7) == HIGH) break;
        lcd.setCursor(0,0);
        lcd.print("F");
		lcd.print(i + 1);
		lcd.print(": ");
      	lcd.print(logs[i].errTag);
        lcd.print("             ");
        lcd.setCursor(0,1);
        lcd.print(logs[i].volt,1);
        lcd.print("V ");
        lcd.print(logs[i].temp,0);
        lcd.print("C @");
        lcd.print(logs[i].timeSec);
        lcd.print("s       ");
        delay(1000);
      }
    }
  }
  
}

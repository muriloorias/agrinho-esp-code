/* pinos que devem ser alterados:
* led verde: 4
* led vermelho: 5
* tela: sda:13 scl: 12
* teclado: fios da prate preta:14 27 26 25 branca 33 32 35 34
* sensor de gas: 34
* Servo 1: pino 15
* Servo 2: pino 18
* Servo 3: pino 19
*/
#include <ESP32Servo.h>
#include <Keypad.h>
#include <LiquidCrystal_I2C.h>
#include <WiFi.h>
#include <HTTPClient.h>

#define pinGreen 3
#define pinRED 16
#define pinYEllOW 4


TaskHandle_t handleFunDetectFire;
TaskHandle_t handleFunIrrigate;
const char* taskDetectFireName = "detect fire";
const char* irrigateName = "irrigate";


LiquidCrystal_I2C lcd(0x27, 20, 4);


const byte ROWS = 4;
const byte COLS = 4;


char keys[ROWS][COLS] = {
    {'1', '2', '3', 'A'},
    {'4', '5', '6', 'B'},
    {'7', '8', '9', 'C'},
    {'*', '0', '#', 'D'}};


byte rowPins[ROWS] = {19, 15, 26, 12};
byte colPins[COLS] = {14, 13, 27, 23};
Keypad keypad = Keypad(makeKeymap(keys), rowPins, colPins, ROWS, COLS);


bool isConnectedToInternet = false;
Servo servo, servo2, servo3;
bool fogoAtivo = false;


void fire() {
    servo.write(0);
    servo2.write(0);
    servo3.write(0);
    delay(1000);
    servo.write(180);
    servo2.write(180);
    servo3.write(180);
    delay(1000);
}


void conectToWifi() {
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Vamos comecar!");
    delay(1500);


    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Ligar internet?");
    lcd.setCursor(0, 1);
    lcd.print("A:Sim  B:Nao");


    while (true) {
        char key = keypad.getKey();
        if (key == 'A') {
            lcd.clear();
            lcd.print("Escaneando...");
            int n = WiFi.scanNetworks(false, true);


            if (n <= 0) {
                lcd.clear();
                lcd.print("Nenhuma rede");
                delay(2000);
                continue;
            }


            struct NetInfo { String ssid; int rssi; };
            NetInfo nets[3];
            int redesParaMostrar = min(n, 3);


            for (int i = 0; i < redesParaMostrar; i++) {
                nets[i] = {WiFi.SSID(i), WiFi.RSSI(i)};
            }


            lcd.clear();
            for (int i = 0; i < redesParaMostrar; i++) {
                lcd.setCursor(0, i);
                lcd.print(char('A' + i));
                lcd.print(": ");
                lcd.print(nets[i].ssid.substring(0, 10));
            }
            lcd.setCursor(0, 3);
            lcd.print("Escolha A B C");


            while (true) {
                char k = keypad.getKey();
                if (k >= 'A' && k <= 'C') {
                    int index = k - 'A';
                    String ssidEscolhida = nets[index].ssid;


                    // Entrada de senha
                    lcd.clear();
                    lcd.print("Senha:");
                    lcd.setCursor(0, 1);
                    String senha = "";
                    lcd.setCursor(0, 3);
                    lcd.print("para continuar #");


                    while (true) {
                        char s = keypad.getKey();
                        if (s) {
                            if (s == '#') break;
                            else if (s == '*') {
                                if (senha.length() > 0) {
                                    senha.remove(senha.length() - 1);
                                    lcd.setCursor(senha.length(), 1);
                                    lcd.print(" ");
                                    lcd.setCursor(senha.length(), 1);
                                }
                            } else {
                                if (senha.length() < 16) {
                                    senha += s;
                                    lcd.print('*');
                                }
                            }
                        }
                    }


                    lcd.clear();
                    lcd.print("Conectando...");
                    WiFi.begin(ssidEscolhida.c_str(), senha.c_str());


                    int tentativas = 0;
                    while (WiFi.status() != WL_CONNECTED && tentativas < 20) {
                        delay(500);
                        lcd.print(".");
                        tentativas++;
                    }


                    lcd.clear();
                    if (WiFi.status() == WL_CONNECTED) {
                        lcd.print("Conectado!");
                        lcd.setCursor(0, 1);
                        lcd.print(WiFi.localIP());
                        isConnectedToInternet = true;
                        Serial.println("WiFi conectado!");
                        delay(3000);
                    } else {
                        lcd.print("Falha :(");
                        isConnectedToInternet = false;
                        Serial.println("Falha na conexao.");
                        delay(2000);
                    }
                    return;
                }
            }
        } else if (key == 'B') {
            lcd.clear();
            lcd.print("Modo offline");
            isConnectedToInternet = false;
            Serial.println("Modo offline escolhido.");
            delay(1500);
            return;
        }
    }
}


void pushApi() {
    
}


void detectFireTask(void * parameter) {
    for(;;) {
        int estadoBotao = digitalRead(25);


        if (estadoBotao == HIGH && !fogoAtivo) {
            lcd.clear();
            lcd.print("Fogo detectado!");
            Serial.println("Fogo detectado!");
            fire();
            fogoAtivo = true;


            digitalWrite(pinRED, HIGH);
            digitalWrite(pinGreen, LOW);
            digitalWrite(pinYEllOW, LOW);
        }
        else if (estadoBotao == LOW && fogoAtivo) {
            lcd.clear();
            lcd.print("Baixo risco");
            Serial.println("Baixo risco");
            servo.write(0);
            servo2.write(0);
            servo3.write(0);
            fogoAtivo = false;


            digitalWrite(pinGreen, HIGH);
            digitalWrite(pinRED, LOW);
            digitalWrite(pinYEllOW, LOW);
        }


        vTaskDelay(500 / portTICK_PERIOD_MS);
    }
}


void irrigacaoTask(void * parameter) {
    for(;;) {
        static int vezesclicado = 0;


        char key = keypad.getKey();
        if (key == 'C') {
            vezesclicado++;
            lcd.clear();
            lcd.setCursor(0, 0);
            lcd.print("Irrigando...");
            Serial.println("Irrigando...");
            fire();
        }
        else if (vezesclicado >= 2) {
            lcd.clear();
            lcd.setCursor(0, 0);
            lcd.print("Irrigacao parada");
            Serial.println("Irrigacao parada");
            vezesclicado = 0;
        }


        vTaskDelay(200 / portTICK_PERIOD_MS);
    }
}


void setup() {
    Serial.begin(9600);
    lcd.init();
    lcd.backlight();


    WiFi.mode(WIFI_STA);
    WiFi.disconnect(true);


    pinMode(pinGreen, OUTPUT);
    pinMode(pinRED, OUTPUT);
    pinMode(pinYEllOW, OUTPUT);
    pinMode(25, INPUT);


    servo.attach(5);
    servo2.attach(17);
    servo3.attach(18);


    servo.write(0);
    servo2.write(0);
    servo3.write(0);


    conectToWifi();


    lcd.clear();
    lcd.print("Entrando no loop");
    Serial.println("Setup finalizado!");
    delay(2000);


    xTaskCreatePinnedToCore(
        detectFireTask,        
        taskDetectFireName,    
        4096,                  
        NULL,                  
        1,                    
        &handleFunDetectFire,  
        0                      
    );


    xTaskCreatePinnedToCore(
        irrigacaoTask,        
        irrigateName,          
        4096,                  
        NULL,                  
        1,                    
        &handleFunIrrigate,    
        1                      
    );
}


void loop() {
    if (isConnectedToInternet) {
        pushApi();
    }
    delay(5000);
}




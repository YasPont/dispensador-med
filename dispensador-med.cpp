#include <Servo.h> 				//Biblioteca para controlar os servomotores
#include <LiquidCrystal.h>		//Biblioteca para controlar o visor LCD 
#include <Keypad.h>				//Bivlioteca para controlar o teclado matricial 

// CONFIGURAÇÕES DO KEYPAD
const byte ROWS = 4; // Define que o teclado tem 4 linhas 
const byte COLS = 4; // Define que o teclado tem 4 colunas 
char keys[ROWS][COLS] = { // Mapeia os caracteres de cada tecla 
  {'1','2','3','A'},
  {'4','5','6','B'},
  {'7','8','9','C'},
  {'*','0','#','D'}
};
//Define em quais pinos do arduino as linhas e colunas estão ligados 
byte rowPins[ROWS] = {A0, A1, A2, A3}; // pinos das linhas 
byte colPins[COLS] = {13, 10, 9, 0};   // pinos das colunas
// Cria o objeto 'keypad' para ser usado no código 
Keypad keypad = Keypad(makeKeymap(keys), rowPins, colPins, ROWS, COLS);

//Define os pinos do LCD: RS, E, D4, D5, D6, D7
LiquidCrystal lcd(12, 11, 2, 3, 4, 5);
Servo servos[3]; //Cria um 'array' (linha) para controlar 3 servomotores
const int servoPins[3] = {6, A4, A5}; //Onde os pinos de sinal dos servos estão conectados


struct Medicamento {  
  int intervalo;     // Guarda o tempo de espera em horas 
  int estoque;       // Guarda quantas pípulas restamm 
  long tempoRestante; // controlador regressivo em segundos 
};

//Cria os 3 compartimentos com valores iniciais(intervalo, Estoque, Tempo inicial)
Medicamento comp[3] = { 
  {8, 10, 28800}, //R1: 8h, 10 uni, inicio com 28000 segundos (8 horas)
  {12, 5, 43200}, //R2: 12h, 5 uni
  {4, 2, 14400}   //R3: 4h, 2 uni
};

const int ledPin = 7; // pino do LED de alerta visual 
const int buzzerPin = 8; // pino do Buzzer de alerta sonoro
unsigned long milisAnterior = 0; //variável para controlar o tempo sem travar o código
int dosesDiarias = 0; // contador de adesão do tratamento
  
void setup() { 
  lcd.begin(16, 2); // Inicia o LCD com 16 colunas e 2 linhas 
  pinMode(ledPin, OUTPUT);  //define o LED com saída de energia 
  pinMode(buzzerPin, OUTPUT); // define o Buzzer com saída de som 
  
  for(int i=0; i<3; i++) {
    servos[i].attach(servoPins[i]); //liga cada servo ao seu pino
    servos[i].write(0);  // Garante que todos commecem na posição 0 graus (fechado)
  }
  
  lcd.print("SISTEMA RAITEC");  // Mensagem de abertura
  lcd.setCursor(0, 1);          // pula para a segunda linha 
  lcd.print("BEM-VINDO");		// mensagem de boas vindas
  delay(3000);					// espera de 3 segundos
  lcd.clear();					// limpa tela 
}

void loop() {
  atualizarCronometro(); // chama a função que diminui o tempo a cada segundo
  verificarDispensacao(); // chama a função que checa se o tempo chegou a zero 
  
  char key = keypad.getKey(); // verifica se alguma teccla foi precionada 
  if (key == 'A') exibirRelatorio(); // se apertar A, mostra estoque 
  if (key == 'B') cadastrarMedicamento(); //se apertar B, entra no menu de cadastro
  if (key == '#') modoApresentacao(); // se apertar #, acelera o tempo para o teste 
}

void atualizarCronometro() {
  unsigned long milisAtual = millis(); //pega o tempo atual do arduino
  if (milisAtual - milisAnterior >= 1000) { //se passou 1000ms (1 segundo)
    milisAnterior = milisAtual;  // reseta a referência 
    for (int i = 0; i < 3; i++) {
      if (comp[i].tempoRestante > 0) {
        comp[i].tempoRestante--; //diminui 1 segundo de cada rémedio 
      }
    }
    mostrarStatus(); // atualiza os nueros no visor 
  }
}

void mostrarStatus() {
  // R1 e R3 mostram horas e minutos (tempo/ 3600 = horas | % 3600/60 = minutos)
  lcd.setCursor(0, 0);
  lcd.print("R1:"); lcd.print(comp[0].tempoRestante / 3600); lcd.print("h"); 
  lcd.print((comp[0].tempoRestante % 3600) / 60); lcd.print("m  ");
  
  lcd.setCursor(9, 0); // posiciona R2 no canto superior direito
  lcd.print("R2:"); lcd.print(comp[1].tempoRestante / 3600); lcd.print("h");
  
  lcd.setCursor(0, 1); // posicionam R3 na linha de baixo 
  lcd.print("R3:"); lcd.print(comp[2].tempoRestante / 3600); lcd.print("h");
  lcd.print((comp[2].tempoRestante % 3600) / 60); lcd.print("m  ");
}

void verificarDispensacao() {
  for (int i = 0; i < 3; i++) {
    // se o cronometro zerar e houver pipula no estoque....
    if (comp[i].tempoRestante <= 0 && comp[i].estoque > 0) {
        dispensar(i); // liberar remedio
    } else if (comp[i].estoque <= 0 && comp[i].tempoRestante <= 0) {
        digitalWrite(ledPin, HIGH); //se estiver vazio, o  LED fica aceso direto avisando
    }
  }
}

void dispensar(int id) {
  lcd.clear();
  lcd.print("HORA DO REMEDIO");
  lcd.setCursor(0, 1);
  lcd.print("RETIRAR R"); lcd.print(id + 1);
  
  servos[id].write(90); // Gira o motor para abrir a gaveta 
  alertasAcessibilidade(); // Ativa som e luz por alguns segundos 
  servos[id].write(0); // fecha a gaveta 
  
  comp[id].estoque--;  //tira uma pípula do estoque 
  dosesDiarias++; // incremento toda vez que o rémedio for entregue 
  
  comp[id].tempoRestante = (long)comp[id].intervalo * 3600;  //Reinicia o cronômetro
  lcd.clear();
}

void alertasAcessibilidade() {
  for (int i = 0; i < 15; i++) {  //Repete o sinal 15 vezes
    digitalWrite(ledPin, HIGH);   // liga luz
    tone(buzzerPin, 440);         // liga som (nota lá)
    delay(200);					  // espera 0,2 segundo
    digitalWrite(ledPin, LOW);	  // desliga luz
    noTone(buzzerPin);			  // desliga som
    delay(200);					  // espera 0,2 segundo
  }
}

// FUNÇÃO DE CADASTRO
void cadastrarMedicamento() {
  lcd.clear();
  lcd.print("NOVO REMEDIO");
  lcd.setCursor(0, 1);
  lcd.print("R(1-3): ");
  
  char idChar = esperarTecla(); // Aguarda você escolher qual remédio (1, 2 ou 3)
  int id = idChar - '1';        // Converte texto em número para o código entender

  if (id >= 0 && id < 3) {
    lcd.clear();
    lcd.print("HORAS:"); //pede o tempo
    lcd.setCursor(0, 1);
    char h1 = esperarTecla(); lcd.print(h1);
    char h2 = esperarTecla(); lcd.print(h2);
    int horas = ((h1 - '0') * 10) + (h2 - '0'); // transforma dois toques em um número só
	// por exemplo, '0' e '8'. O código faz a conta: (0 x 10) + 8 = 8 horas
    
    lcd.clear();
    lcd.print("QTD PILULAS:"); //pede a quantidade de pipulas colocadas 
    lcd.setCursor(0, 1);
    char q1 = esperarTecla(); lcd.print(q1);
    char q2 = esperarTecla(); lcd.print(q2);
    int qtd = ((q1 - '0') * 10) + (q2 - '0'); // '0' e '3' : (0 x 10) + 3 = 3 p[ilula
    
    comp[id].intervalo = horas; // salvar o novo intervalo 
    comp[id].estoque = qtd;     // salvar o novo toque 
    comp[id].tempoRestante = (long)horas * 3600;  //inicia a contagem agora
    
    lcd.clear();
    lcd.print("SALVO COM SUCESSO");
    delay(2000);
  }
  lcd.clear();
}

// FUNÇÃO PARA USAR NA APRESENTAÇÃO 
void modoApresentacao() {
  lcd.clear();
  lcd.print("MODO DEMO ATIVO");
  lcd.setCursor(0, 1);
  lcd.print("LIBERANDO EM 5S");
  delay(1500);
  for(int i = 0; i < 3; i++) {
    comp[i].tempoRestante = 5; // Todos os remédios saem em 5 segundos
  }
}

char esperarTecla() {
  char k = keypad.getKey();
  while (!k) { //Enquantto nenhuma tecla for apertada
    k = keypad.getKey();
    atualizarCronometro(); // ...o relogio continua rodando em background
  }
  return k; // quando apertar, devolve a tecla precionada
}

void exibirRelatorio() {
  lcd.clear();
  lcd.print("RELAT. DO DIA:");
  lcd.setCursor(0, 1);
  lcd.print("DOSES TOMADAS: "); lcd.print(dosesDiarias);
  delay(3500); // Tempo para leitura do total geral

  for(int i=0; i<3; i++) {
    lcd.clear();
    lcd.print("R"); lcd.print(i+1); lcd.print(" ESTOQUE:");
    lcd.setCursor(0, 1);
    lcd.print("RESTANTE: "); lcd.print(comp[i].estoque);
    delay(2000);
  }
  lcd.clear();
}
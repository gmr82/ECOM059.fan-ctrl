// autor: Wolfshohle

// Bibliotecas utilizadas
#include <Wire.h> // Comunicação I2C do Arduino
#include <LiquidCrystal_I2C.h> // Controle do dislpay LCD
#include <OneWire.h> // Comunicação digital da temperatura
#include <DallasTemperature.h> // Solicitação e leitura da temperatura
#include <math.h> // Validação dos valores numéricos

// Declarando pinos do arduino para ajudar
const uint8_t pino_PWM = 3; // Pino conectado no MOSFET
const uint8_t pino_SONDA = 4; // Pino conectado no meio da sonda

// Constantes de temporização
const unsigned long periodo = 2000; // 2 segundos - Intervalos de leituras da sonda
const unsigned long conversao = 750; // 750ms - Tempo reservado para o sensor realizar a medição
const unsigned long partida = 800; // 800ms - Duração de impulso de partida do cooler

// Criando objetos
OneWire bus(pino_SONDA); // Objeto responsável pela comunicação OneWire da sonda
DallasTemperature sonda(&bus); // Objeto responsável pelo controle da sonda.
LiquidCrystal_I2C lcd(0x27, 16, 2); // Objeto responsável pelo LCD

// Variáveis globais
unsigned long inicio; // Inicio da solicitação de temperatura 
unsigned long inicioPartida; // Inicio do impulso do cooler
bool pendente = false; // Indica conversão em andamento
bool impulso = false; // Indica que o cooler está no impulso de partida
float temperatura = NAN; // Temperatura medida
uint8_t alvo = 100; // PWM desejado
uint8_t aplicado = 100; // PWM aplicado


// Função de controle
// Esta função recebe uma temperatura e retorna um percentual de PWM
uint8_t controle(float t)
{
  // Medida de segurança para fazer o sensor rodar no máximo em caso de falha
  if(!isfinite(t))
  {
    return 100;
  }
  // Se a temperatura for menor que 28 retorna 0
  if(t < 28)
  {
    return 0;
  }
  // Se a temperatura for menor que 38 retorna 30
  if(t < 30)
  {
    return 30;
  }
  // Se a temperatura for menor que 33 retorna 50
  if(t < 33)
  {
    return 50;
  }
  // Se a temperatura for menor que 36 retorna 75
  if(t < 36)
  {
    return 75;
  }

  // Se for maior que 36 retorna 100
  return 100;
}


// Função que aplica o PWM
void pwm(uint8_t p)
{
  aplicado = p; // Armazena a porcentagem que será aplicada

  // O analogWrite trabalha com valores de 0 a 255;
  // Estamos trabalhando com porcentagens entre 0 e 100
  // Fazemos uma conversão PWM = (p * 255)/100
  // O +50 arredonda e o U indica que é uma constante inteira e positiva
  analogWrite(pino_PWM, (p * 255U + 50U) / 100U);
}


// Atualiza o coocler
void atualizacooler(unsigned long agora)
{
  // Se o PWM desejado for 0, cancela o impulso, desliga o cooler
  // e encerra a função
  if(alvo == 0)
  {
    impulso = false;
    pwm(0);
    return;
  }

  // Se o PWM desejado for maior que 0 e o aplicadoa ainda for 0
  // o programa parte o cooler 
  if(aplicado == 0)
  {
    impulso = true;
    inicioPartida = agora;
  }

  // Se já se passaram 800ms o programa para o cooler
  if(impulso && agora - inicioPartida >= partida)
  {
    impulso = false;
  }

  // Aplica o PWM
  if(impulso == true)
  {
    pwm(100);
  }
  else
  {
    pwm(alvo);
  }
}


// Amostra tudo
void mostra() 
{
  // Posiciona o cursor em 0,0
  lcd.setCursor(0, 0);
  // Limpa inicialmente
  lcd.print("                ");

  // Em 0,0 escreve temp: 
  lcd.setCursor(0, 0);
  lcd.print("Temp: ");

  // Printa a temperatura
  if (isfinite(temperatura))
  {
    // Printa a temperatura com 1 casa decimal
    lcd.print(temperatura, 1);
    lcd.print(" C");
  }
  // Do contrário printa erro
  else
  {
    lcd.print("ERRO");
  }

  // Posiciona o cursor em 0,1
  lcd.setCursor(0, 1);
  // Limpa o display
  lcd.print("                ");

  // Printa o PWM usado em 0,1
  lcd.setCursor(0, 1);
  lcd.print("PWM: ");
  lcd.print(aplicado);
  lcd.print("%");
}


// Solicitando nova medição do sensor
void solicita()
{
  // Solicita nova medição de temperatura
  sonda.requestTemperature();

  inicio = millis(); // Armazena o instante em que a conversão começou
  pendente = true; // Sinaliza que está convertendo a temperatura
}


// Função de configuração inicial
void setup()
{
  pinMode(pino_PWM, OUTPUT); // Define o pino 3 como saída
  pwm(100); // Define o PWM inicial para 100%

  Serial.begin(9600); // Inicia a comunicação serial com taxa de 9600 bps

  sonda.begin(); // Inicializa a comunicação com a sonda
  sonda.setResolution(12); // Configura o sensor para 12bits (0,0625 C)
  sonda.setWaitForConversion(false); // Faz com que o programa espere a conversão antes de continuar

  lcd.init(); // Inicia o LCD
  lcd.backlight(); // Liga a luz de fundo
  mostra(); // Mostra o estado inicial

  solicita(); // Primeira medição
}


// Função de looping
void loop()
{
  // Obtei o instante atual
  unsigned long agora = millis();

  // Verifica se a conversão terminou
  if(pendente && agora - inicio > conversao)
  {
    // Obtém a temperatura em graus celcius
    // O 0 indica que o sensor está no barramento OneWire
    float t = sonda.getTempByIndex(0);

    // Verificação de segurança
    // Verifica se a temperatura está dentro da zona de operação do sensor
    if(isfinite(t) && t >= -55 && t <= 125)
    {
      temperatura = t;
    } 
    else
    {
      temeratura = NAN;
    }

    // Enviamos a temperatura recebida para função controle
    alvo = controle(temperatura);
    pendente = false;

    // Atualiza o acionamento do cooler e as informações do LCD
    atualizacooler(agora);
    mostra();

    // Printa os dados no serial do arduino
    Serial.print(F("Temp C: "));
    Serial.print(temperatura);
    Serial.print(F("; PWM %: "));
    Serial.println(aplicado);
  }

  // Solicita uma nova medição
  if(!pendente && agora - inicio >= periodo)
  {
    solicita();
  }

  // Salvamos o pwm aplicado
  uint8_t anterior = aplicado;

  // Atualizamos o cooler
  atualizacooler(millis());

  // Verifica se o PWM mudou
  if(anterior != aplicado)
  {
    mostra();
  }
}
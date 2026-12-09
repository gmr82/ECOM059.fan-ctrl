# ECOM059 Fan Controller

![Arduino Uno](https://img.shields.io/badge/Arduino-Uno-00979D?logo=arduino&logoColor=white)
![C++](https://img.shields.io/badge/C%2B%2B-Arduino-00599C?logo=cplusplus&logoColor=white)
![PWM](https://img.shields.io/badge/PWM-25%20kHz-6f42c1)

Controlador térmico de ventoinha PWM desenvolvido para Arduino Uno. O firmware mede a temperatura com um **DS18B20**, ajusta automaticamente a velocidade de uma ventoinha de 12 V por meio de um sinal **PWM de 25 kHz**, calcula sua rotação pelo sinal de tacômetro e exibe tudo em um **LCD 16x2**.


## Funcionalidades

- controle automático de velocidade de acordo com a temperatura;
- PWM de 25 kHz gerado pelo Timer 1 do ATmega328P;
- leitura de temperatura não bloqueante com o sensor DS18B20;
- medição de rotação em RPM por interrupção externa;
- atualização do LCD a cada 500 ms;
- exibição de temperatura, duty cycle e RPM em tempo real;
- fail-safe que aciona a ventoinha em 100% quando o sensor é desconectado;
- parâmetros da curva térmica concentrados no início do código.

## Como funciona

O firmware aplica uma curva linear entre **31 °C** e **73 °C**:

| Temperatura | Duty cycle |
|---|---:|
| até 31 °C | 0% |
| entre 31 °C e 73 °C | proporcional à temperatura |
| a partir de 73 °C | 100% |
| sensor desconectado | 100% |

Na faixa intermediária, o controle segue aproximadamente esta relação:

```text
duty (%) = (temperatura - 31) / (73 - 31) * 100
```

O resultado é limitado ao intervalo de 0% a 100% e arredondado para o inteiro mais próximo. A constante `TEMP_HYST_C` está definida em 2 °C para a borda inferior; na implementação atual, porém, a interpolação é limitada a 0% abaixo de 31 °C.

O tacômetro é amostrado em janelas de 500 ms. Considerando uma ventoinha que produz **dois pulsos por volta**, o cálculo usado é:

```text
RPM = pulsos contados em 500 ms * 60
```

## Hardware necessário

- Arduino Uno ou placa baseada no ATmega328P;
- ventoinha PWM de 12 V com quatro fios;
- fonte externa de 12 V adequada à ventoinha;
- sensor de temperatura DS18B20;
- resistor de 4,7 kΩ para o barramento 1-Wire;
- display LCD 16x2 compatível com HD44780;
- resistor de aproximadamente 7 kΩ ou potenciômetro para o contraste do LCD;
- protoboard e jumpers.

## Pinagem

### Ventoinha

| Sinal | Arduino | Observação |
|---|---:|---|
| PWM | D9 | saída de 25 kHz pelo Timer 1 |
| TACH | D2 | entrada com `INPUT_PULLUP` e interrupção em borda de descida |
| alimentação | fonte externa de 12 V | não alimente a ventoinha pelo pino de 5 V do Arduino |
| GND | GND comum | una o GND da fonte de 12 V ao GND do Arduino |

### Sensor DS18B20

| Pino do sensor | Conexão |
|---|---|
| VDD | 5 V |
| GND | GND |
| DQ | D4, com resistor de 4,7 kΩ entre DQ e 5 V |

### LCD 16x2

O display opera em modo paralelo de 4 bits.

| LCD | Arduino |
|---|---:|
| RS | A4 |
| E | A5 |
| D4 | A0 |
| D5 | A1 |
| D6 | A2 |
| D7 | A3 |
| V0 | contraste, com aproximadamente 7 kΩ para GND |

> Os pinos A0 a A5 são usados como GPIO digitais. O projeto não utiliza um módulo I2C para o LCD.

## Montagem

1. Faça todas as conexões com as fontes desligadas.
2. Ligue o DS18B20 ao pino D4 e instale o pull-up de 4,7 kΩ.
3. Conecte o LCD conforme a tabela de pinagem.
4. Conecte os sinais PWM e TACH da ventoinha aos pinos D9 e D2.
5. Alimente a ventoinha com a fonte externa de 12 V.
6. Una o GND da fonte externa ao GND do Arduino.
7. Revise a montagem antes de energizar o circuito.

## Preparação do ambiente

O projeto pode ser compilado e enviado pela [Arduino IDE](https://www.arduino.cc/en/software).

Instale pelo Library Manager:

- `OneWire`, de Paul Stoffregen;
- `DallasTemperature`, de Miles Burton.

A biblioteca `LiquidCrystal` já acompanha a instalação padrão da Arduino IDE.

## Compilação e upload

1. Clone o repositório:

   ```bash
   git clone https://github.com/gmr82/ECOM059.fan-ctrl.git
   cd ECOM059.fan-ctrl
   ```

2. Abra `firmware/firmware.ino` na Arduino IDE.
3. Selecione **Arduino Uno** em **Tools > Board**.
4. Selecione a porta serial correta.
5. Clique em **Upload**.

Após a inicialização, o LCD passa a mostrar informações no formato:

```text
T:34.5°C PWM:8%
Fan: 720 RPM
```

## Personalização da curva

Os principais parâmetros ficam no início do firmware:

```cpp
constexpr float TEMP_MIN_C = 31.0f;
constexpr float TEMP_MAX_C = 73.0f;
constexpr float TEMP_HYST_C = 2.0f;
constexpr uint8_t DUTY_MIN = 0;
constexpr uint8_t DUTY_MAX = 100;
```

Altere esses valores de acordo com a faixa térmica e os limites seguros do seu sistema. Algumas ventoinhas não partem com duty cycles muito baixos; nesse caso, ajuste `DUTY_MIN` e valide o comportamento no hardware real.

## Estrutura do repositório

```text
.
├── firmware/
│   └── firmware.ino              # firmware principal
├── drafts/
│   ├── DS18B20.test.ino          # teste isolado do sensor
│   └── projeto.ino               # protótipo anterior
└── docs/
    └── Projeto_2_Controle_Ventoinha.pdf
```

Os arquivos em `drafts/` e `docs/` registram etapas anteriores do projeto e podem divergir do firmware principal.

## Limitações e observações

- O firmware acessa registradores do Timer 1 diretamente e, portanto, foi escrito especificamente para o ATmega328P.
- O Timer 1 fica dedicado ao PWM da ventoinha; bibliotecas que também dependam desse timer podem entrar em conflito.
- O cálculo de RPM pressupõe dois pulsos por revolução. Ajuste a fórmula caso sua ventoinha use outra relação.
- O controle exige uma ventoinha com entrada PWM compatível; não conecte uma carga de potência diretamente ao pino D9.
- A faixa de temperatura deve ser validada para a aplicação real antes de uso contínuo.

## Solução de problemas

| Sintoma | Verificação |
|---|---|
| LCD sem caracteres | confira alimentação, contraste e a ordem de RS/E/D4-D7 |
| `Erro no sensor!` | confira VDD, GND, DQ e o resistor de 4,7 kΩ |
| RPM sempre em zero | confira o fio TACH, o GND comum e a quantidade de pulsos por volta |
| ventoinha não responde | confira a fonte de 12 V, o fio PWM e a compatibilidade com 25 kHz |
| erro ao compilar | instale `OneWire` e `DallasTemperature` pelo Library Manager |

## Contribuindo

Sugestões, correções e melhorias são bem-vindas. Abra uma issue descrevendo o cenário ou envie um pull request com uma alteração objetiva e testada no hardware.
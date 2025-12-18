// Baliza RTTY para HF basada en https://github.com/lu1aat/rtty-arduino-beacon-si5351 
// modificado por  EA5JTT 20251108:
// Hardware:
// - ESP32:  Lilygo T3_V1.6.1 ESP32  (Compilar con TTGO LoRa32-OLED en Arduino IDE) y Lilygo T-Beam
// - Reloj/PLL SI5351
//
// Parametros de proyecto
//- Modo: RTTY 45.45 baudios
//- Modulación: FSK (KEYING por cambio de frecuencia)
//- MARK = tono alto 2125 Hz
//-  SPACE = tono bajo
//-  SHIFT típico = 170 Hz
//- Código:  Baudot / ITA2 (tasas típicas amateur)
// Bits: 
// Start: 0
// 5 o 7 bits de datos (usamos 7)
// Stop: 2 bits en 1
//
// BANDAS HF
// 80m 3,580–3,600 MHz
// 40m 7,035–7,043 MHz
// 30m 10,140-10,150 MHz
// 20m 14,080–14.099 MHz
// 17m 18,095-18,105 MHz
// 15m 21,080-21,110 MHz
// 12m 24,915-24,929 MHz
// 10m 28,080-28,150MHz
/*
 * Copyright (C) 2025 Juan Pablo Sanchez EA5JTT
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2
 * as published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA 02111-1307 USA
 */
#define MARK 1
#define SPACE 0

#include <si5351.h>
Si5351 si5351;

// OLED
#include <SPI.h>
#include <Adafruit_GFX.h>
#include "Adafruit_SSD1306.h"
#include "Fixed8x16.h"
// OLED I2C pins Lilygo T-Beam / T3 
#define OLED_RST NOT_A_PIN
#define OLED_SDA 21
#define OLED_SCL 22
Adafruit_SSD1306 display(OLED_RST);

// Segundos de espera por cada nuevo ciclo
const int SLEEP_SEC = 30;
// Frecuencia
// long FREQ = 1440520000UL; // 144.052 MHz
long FREQ = 1408000000UL; // 144.052 MHz
//Mensaje
char MESSAGE[] = "CQ CQ CQ DE EA5JTT EA5JTT TEST ";
// char MESSAGE[] = "CQ CQ CQ DE ABCDEFGHIJKLMNOPQRSTUVWXYZ 0123456789";

//
// TONES, mark and space
//
const long markFreqHz  = 212500UL;
const long shiftFreqHz =  17000UL;
const long spaceFreqHz = markFreqHz - shiftFreqHz;
// 45.45 baudios de velocidad
const int toneDurationMs = 20;

// Send mark/space tones to a pin
void toneSwitch(bool mark) {
  long switchFreq = FREQ + markFreqHz;
  if (!mark) {
    switchFreq = switchFreq - shiftFreqHz;
  }
  Serial.println(switchFreq);
  si5351.set_freq(switchFreq, SI5351_CLK1);
}

//
// ASCII + custom to Baudot symbols
//
// 0-9 group is ASCII 48-57 located fom 26 to 35
// A-Z group is ASCII 65-90 located from 0 to 25
int symbolTable[][5] = {
  {1, 1, 0, 0, 0},           // 0  A
  {1, 0, 0, 1, 1},           // 1  B
  {0, 1, 1, 1, 0},          // 2  C
  {1, 0, 0, 1, 0},          // 3  D
  {1, 0, 0, 0, 0},           // 4  E
  {1, 0, 1, 1, 0},           // 5  F
  {0, 1, 0, 1, 1},           // 6  G
  {0, 0, 1, 0, 1},           // 7  H
  {0, 1, 1, 0, 0},           // 8  I
  {1, 1, 0, 1, 0},           // 9  J
  {1, 1, 1, 1, 0},           // 10 K
  {0, 1, 0, 0, 1},          // 11 L
  {0, 0, 1, 1, 1},           // 12 M
  {0, 0, 1, 1, 0},           // 13 N
  {0, 0, 0, 1, 1},           // 14 O
  {0, 1, 1, 0, 1},           // 15 P
  {1, 1, 1, 0, 1},          // 16 Q
  {0, 1, 0, 1, 0},           // 17 R
  {1, 0, 1, 0, 0},           // 18 S
  {0, 0, 0, 0, 1},           // 19 T
  {1, 1, 1, 0, 0},          // 20 U
  {0, 1, 1, 1, 1},            // 21 V
  {1, 1, 0, 0, 1},            // 22 W
  {1, 0, 1, 1, 1},            // 23 X
  {1, 0, 1, 0, 1},            // 24 Y
  {1, 0, 0, 0, 1},            // 25 Z
  {0, 1, 1, 0, 1},   // 26 0
  {1, 1, 1, 0, 1},   // 27 1
  {1, 1, 0, 0, 1},   // 28 2
  {1, 0, 0, 0, 0},   // 29 3
  {0, 1, 0, 1, 0},   // 30 4
  {0, 0, 0, 0, 1},   // 31 5
  {1, 0, 1, 0, 1},   // 32 6
  {1, 1, 1, 0, 0},   // 33 7
  {0, 1, 1, 0, 0},   // 34 8
  {0, 0, 0, 1, 1},   // 35 9
  {0, 0, 1, 0, 0},   // 36 SPACE
  {0, 0, 0, 1, 0},   // 37 CR
  {0, 1, 0, 0, 0},   // 38 LF
  {1, 1, 0, 1, 1},   // 39 NUMBERS
  {1, 1, 1, 1, 1}    // 40 LETTERS
};

void rttyTxBits(int bits[]) {
  // Start bit
  rttyStartBit();

  // 5 data bits
  for(byte i = 0; i < 5; i++) {
    int symbol = 0;
    symbol = bits[i];

    toneSwitch(symbol);
    delay(toneDurationMs);
  }

  // Stop bit
  rttyStopBit();
}

// Switch RTTY mode from numbers to letters, true for letters
void rttyMode(bool letters) {
  if(letters) {
    rttyTxBits(symbolTable[40]);
  } else {
    rttyTxBits(symbolTable[39]);
  }
}

// Send start bit (a single SPACE)
void rttyStartBit() {
  // Start bit
  toneSwitch(SPACE);
  delay(toneDurationMs);
}

// Send a stop bit (a MARK with 1.5x tone duration)
void rttyStopBit() {
  // Stop bit
  toneSwitch(MARK);
  delay(toneDurationMs * 1.5);
}

void rttyTx(char message[]) {

  // Start modulation
  si5351.output_enable(SI5351_CLK1, 1);
  Serial.println("Si5351 OUTPUT ENABLED");

  // Set MARK for 200ms
  toneSwitch(MARK);
  delay(200);

  // Evita comerse los primeros caracteres
  rttyMode(true);

  // Insert CR/LF al inicio
  rttyTxBits(symbolTable[37]); // CR
  rttyTxBits(symbolTable[38]); // LF

  bool numbersMode = false;
  bool numbersModePrev = false;

  // Para mostrar en OLED
  int cursorX = 0;
  int cursorY = 40;
  display.setCursor(cursorX, cursorY);

  for (byte i = 0; i < sizeof(MESSAGE) - 1; i++) {
    Serial.println(message[i]);

    int symbolIndex = 0;
    int symbolShift = 65;

    // Números
    if (message[i] < 58 && message[i] != 32) {
        numbersMode = true;
        symbolShift = 22;
        if(!numbersModePrev) rttyMode(false);
    } else {
        // Letras
        numbersMode = false;
        if(numbersModePrev) rttyMode(true);
    }
    numbersModePrev = numbersMode;

    symbolIndex = message[i] - symbolShift;

    // Evita valores fuera de rango
    if (symbolIndex < 0 || symbolIndex > 40) symbolIndex = 36; // SPACE

    // Transmitir
    rttyTxBits(symbolTable[symbolIndex]);

    // Mostrar en OLED
    display.write(message[i]);        // Dibuja el carácter
    display.display();                // Actualiza pantalla
    cursorX += 8;                     // Avanza cursor (depende del tamaño de fuente)
    if (cursorX > 120) {              // Si llega al borde, baja una línea
      cursorX = 0;
      cursorY += 16;
      display.setCursor(cursorX, cursorY);
    }
  }

  // End of message
  rttyMode(true);
  rttyTxBits(symbolTable[37]); // CR
  rttyTxBits(symbolTable[38]); // LF

  // End modulation
  si5351.output_enable(SI5351_CLK1, 0);
  Serial.println("TX END");
}


//
// Setup
//
void setup() {
  // Set output PIN as OUTPUT 
  //pinMode(LED_PIN, OUTPUT);
  Serial.begin(115200);
  delay(1000);
  Serial.println("Inicio setup");
  // OLED display
  display.begin(SSD1306_SWITCHCAPVCC, 0x3C, true, OLED_SDA, OLED_SCL);
  display.clearDisplay();
  display.setFont(&Fixed8x16);
  display.setTextColor(WHITE);
  display.setCursor(0, 12);
  display.println("RTTY TX - EA5JTT");
  display.display();

  // Initialize Si5351, select frecuency, output and set power.
   if (!si5351.init(SI5351_CRYSTAL_LOAD_8PF, 0, 0)) {
      Serial.println("[ERROR] No se detectó el Si5351.");
    while (1);
  }
  si5351.drive_strength(SI5351_CLK1, SI5351_DRIVE_2MA);
  si5351.set_freq(FREQ + markFreqHz, SI5351_CLK1);
  si5351.output_enable(SI5351_CLK1, 0);
  display.setCursor(0, 26);
  display.println("INIT SI5351");
  display.display();
  Serial.println("INIT SI5351");
  delay(5000UL);
  }
  
  
//
// Loop
//
void loop() {
  // TX
  // OLED SSD1306 de 128×64 píxeles
  display.fillRect(0, 12, 128, 52, BLACK);
  display.display();
  display.setCursor(0,26);
  display.print("f(Hz): ");
  display.println(FREQ);
  display.display();
  rttyTx(MESSAGE);
   delay(5000UL);
  // Sleep
  // OLED SSD1306 de 128×64 píxeles
  display.fillRect(0, 12, 128, 56, BLACK);
  display.display();
  display.setCursor(0,45 );
  display.println("      Espera");
  display.display();
  delay(SLEEP_SEC * 1000UL);
}

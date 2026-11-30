
#include <Arduino.h>
#include "USBAPI.h"
#include "PluggableUSB.h"
#include "MIDIUSB.h"
#include <stm32f1xx.h>

// ==========================================
// ANGELET XTS690 - USB MIDI
// STM32F103C8T6
// ==========================================

// USB PA11 = D-
// USB PA12 = D+
// Jangan gunakan kedua pin USB tersebut.

// PEMETAAN GPIO SEMENTARA
// Mengikuti susunan pin dalam firmware repository.
// WAJIB diverifikasi sebelum disambungkan ke PCB.

const uint32_t pinA[8] = {
    PC13, PC14, PC15, PA0,
    PA1, PA2, PA3, PA4
};

const uint32_t pinB[8] = {
    PA15, PB3, PB4, PB5,
    PB6, PB7, PB8, PB9
};

// MIDI
const uint8_t MIDI_CHANNEL = 0;
const uint8_t BASE_NOTE = 36;
const uint8_t VELOCITY = 100;

// Keyboard Angelet XTS690
const uint8_t TOTAL_KEYS = 61;

// Debounce
const uint8_t DEBOUNCE_LIMIT = 5;

bool keyState[8][8] = {};
uint8_t debounceCount[8][8] = {};

// ==========================================
// MIDI NOTE ON
// ==========================================

void sendNoteOn(uint8_t note) {
    midiEventPacket_t packet = {
        0x09,
        (uint8_t)(0x90 | MIDI_CHANNEL),
        note,
        VELOCITY
    };

    MidiUSB.sendMIDI(packet);
    MidiUSB.flush();
}

// ==========================================
// MIDI NOTE OFF
// ==========================================

void sendNoteOff(uint8_t note) {
    midiEventPacket_t packet = {
        0x08,
        (uint8_t)(0x80 | MIDI_CHANNEL),
        note,
        0
    };

    MidiUSB.sendMIDI(packet);
    MidiUSB.flush();
}

// ==========================================
// MATRIX INITIALIZATION
// ==========================================

void setupMatrix() {

    // Nonaktifkan JTAG, pertahankan SWD.
    RCC->APB2ENR |= RCC_APB2ENR_AFIOEN;

    AFIO->MAPR =
        (AFIO->MAPR & ~(0x7UL << 24)) |
        (0x2UL << 24);

    for (uint8_t i = 0; i < 8; i++) {
        pinMode(pinA[i], INPUT_PULLUP);
        pinMode(pinB[i], INPUT_PULLUP);
    }
}

// ==========================================
// KEYBOARD SCANNER
// ==========================================

void scanKeyboard() {

    for (uint8_t a = 0; a < 8; a++) {

        // Aktifkan satu jalur A.
        pinMode(pinA[a], OUTPUT_OPEN_DRAIN);
        digitalWrite(pinA[a], LOW);

        delayMicroseconds(100);

        for (uint8_t b = 0; b < 8; b++) {

            // 8x8 hanya memiliki 64 posisi.
            // Keyboard kita hanya memiliki 61 tombol.
            uint8_t keyIndex = a * 8 + b;

            if (keyIndex >= TOTAL_KEYS) {
                continue;
            }

            bool pressed =
                (digitalRead(pinB[b]) == LOW);

            if (pressed == keyState[a][b]) {
                debounceCount[a][b] = 0;
            }
            else {

                if (debounceCount[a][b] < DEBOUNCE_LIMIT) {
                    debounceCount[a][b]++;
                }

                if (debounceCount[a][b] >= DEBOUNCE_LIMIT) {

                    keyState[a][b] = pressed;
                    debounceCount[a][b] = 0;

                    uint8_t note = BASE_NOTE + keyIndex;

                    if (pressed) {
                        sendNoteOn(note);
                    }
                    else {
                        sendNoteOff(note);
                    }
                }
            }
        }

        // Lepaskan jalur A.
        pinMode(pinA[a], INPUT_PULLUP);
    }
}

// ==========================================
// SETUP
// ==========================================

void setup() {

    setupMatrix();

    USB_Begin();

    while (!USB_Running()) {
        delay(5);
    }
}

// ==========================================
// MAIN LOOP
// ==========================================

void loop() {

    midiEventPacket_t packet;

    do {
        packet = MidiUSB.read();
    } while (packet.header != 0);

    scanKeyboard();

    delay(1);
}

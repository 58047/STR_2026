#include <iostream>
#include <wiringPi.h>
#include <thread>
#include <atomic>
#include <pthread.h>
#include <cstdint>
#include <unistd.h>
#include "rtUtil.h"

using namespace std;

constexpr int PIN_TX = 4;
constexpr int PIN_RX = 5;

constexpr int BOARD_Logic_Relay = 0;
constexpr int BOARD_Power_Relay = 2;
constexpr int BOARD_PWM 		= 26;
constexpr int BOARD_Rot1 		= 21;
constexpr int BOARD_Rot2 		= 22;


#define DEMI_PERIODE_CLK_US   40    // Demi-période de l'horloge de communication
#define PAUSE_INTER_TRAME_US  500   // Pause entre deux lectures d'angle dans la boucle

atomic<bool> running{true};
atomic<int32_t> angleActuel{0};

void setPrioriteTR(thread& th, int priorite) {
    sched_param params{priorite};
    pthread_setschedparam(th.native_handle(), SCHED_FIFO, &params);
}

int32_t lire_angle() {
    uint32_t data = 0;

    // 1. Attendre que le STM32 soit prêt (RX == HIGH)
    while (digitalRead(PIN_RX) != HIGH) {
        if (!running) return angleActuel.load(memory_order_relaxed);
    }

    // 2. Demander la communication (TX -> LOW)
    digitalWrite(PIN_TX, LOW);

    // 3. Attendre l'acquittement du STM32 (RX -> LOW)
    while (digitalRead(PIN_RX) != LOW) {
        if (!running) {
            digitalWrite(PIN_TX, HIGH);
            return angleActuel.load(memory_order_relaxed);
        }
    }
    usleep(DEMI_PERIODE_CLK_US);

    // 4. Lire les 32 bits
    for (int i = 0; i < 32; i++) {
        digitalWrite(PIN_TX, HIGH);
        usleep(DEMI_PERIODE_CLK_US);

        digitalWrite(PIN_TX, LOW);
        if (digitalRead(PIN_RX) == HIGH) {
            data |= (1U << i);
        }
        usleep(DEMI_PERIODE_CLK_US);
    }

    // 5. Remettre TX au repos (HIGH)
    digitalWrite(PIN_TX, HIGH);
    return static_cast<int32_t>(data);
}

void commSTM32() {
    pinMode(PIN_TX, OUTPUT);
    digitalWrite(PIN_TX, HIGH);
    pinMode(PIN_RX, INPUT);

    while (running) {
        int32_t angleLu = lire_angle();
        if (running) {
            angleActuel.store(angleLu, memory_order_relaxed);
        }
        usleep(PAUSE_INTER_TRAME_US);
    }
}

void motorPID() {
    while (running) {
    	//TO DO
    }
}

void lectureEcran() {
    while (running) {
    	cout << "Angle actuel : " << angleActuel.load(memory_order_relaxed) << endl;

    	usleep(500);
    }
}

int main() {
    wiringPiSetup();

    thread thCommSTM32(commSTM32);
    thread thMotorPID(motorPID);
    thread thLectureEcran(lectureEcran);

    setPrioriteTR(thCommSTM32, 80);
    setPrioriteTR(thMotorPID, 90);
    setPrioriteTR(thLectureEcran, 50);

    cout << "Programme actif pendant 10s..." << endl;
    delay(10000);

    running = false;
    thCommSTM32.join();
    thMotorPID.join();
    thLectureEcran.join();

    return 0;
}

#include <iostream>
#include <wiringPi.h>
#include <thread>
#include <atomic>
#include <pthread.h>
#include <cstdint>
#include <csignal>
#include <unistd.h>
#include <stdbool.h>
#include <math.h>
#include "rtUtil.h"

using namespace std;

constexpr int PIN_TX = 4;
constexpr int PIN_RX = 5;

constexpr int BOARD_Logic_Relay = 0;
constexpr int BOARD_Power_Relay = 2;
constexpr int BOARD_PWM 		= 26;
constexpr int BOARD_Rot1 		= 21;
constexpr int BOARD_Rot2 		= 22;

#define DEMI_PERIODE_CLK_NS   40000   // Demi-période de l'horloge de communication
#define PAUSE_INTER_TRAME_NS  300000   // Pause entre deux lectures d'angle dans la boucle

atomic<bool> running{true};
atomic<int32_t> angleActuel{0};
atomic<int32_t> angleCible{0};

void setPrioriteTR(thread& th, int priorite) {
    sched_param params{priorite};
    pthread_setschedparam(th.native_handle(), SCHED_FIFO, &params);
}

void signal_handler(int signum) {
    running.store(false);
}

int32_t lire_angle() {
    uint32_t data = 0;

    // 1. Attendre que le STM32 soit prêt (RX == HIGH)
    while (digitalRead(PIN_RX) != HIGH) {
        if (!running)
        	return angleActuel.load(memory_order_relaxed);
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
	int64_t reveil_ns = 0;
	now_ns(&reveil_ns);

    // 4. Lire les 32 bits
    for (int i = 0; i < 32; i++) {
    	reveil_ns+=43000;
        digitalWrite(PIN_TX, HIGH);
        sleep_until(reveil_ns);

        reveil_ns+=43000;
        digitalWrite(PIN_TX, LOW);
        if (digitalRead(PIN_RX) == HIGH) {
            data |= (1U << i);
        }
        sleep_until(reveil_ns);
    }

    // 5. Remettre TX au repos (HIGH)
    digitalWrite(PIN_TX, HIGH);
    return static_cast<int32_t>(data);
}

void piloterMoteur(double commande) {
    if (commande > 1023)  commande = 1023;
    if (commande < -1023) commande = -1023;

    if (fabs(commande) < 0.1) {
        digitalWrite(BOARD_Rot1, LOW);
        digitalWrite(BOARD_Rot2, LOW);
        pwmWrite(BOARD_PWM, 0);
        return;
    }

    digitalWrite(BOARD_Rot1, commande < 0 ? HIGH : LOW);
    digitalWrite(BOARD_Rot2, commande > 0 ? HIGH : LOW);

    pwmWrite(BOARD_PWM, (int)fabs(commande));
}

void commSTM32() {
	int64_t reveil_ns = 0;
	now_ns(&reveil_ns);

    pinMode(PIN_TX, OUTPUT);
    digitalWrite(PIN_TX, HIGH);
    pinMode(PIN_RX, INPUT);

    while (running) {
    	reveil_ns+=3300000;
        int32_t angleLu = lire_angle();
        if (running) {
            angleActuel.store(angleLu, memory_order_relaxed);
        }
        sleep_until(reveil_ns);
    }
}

void motorPID() {
    pinMode(BOARD_Logic_Relay, OUTPUT);
    pinMode(BOARD_Power_Relay, OUTPUT);
    pinMode(BOARD_PWM, PWM_OUTPUT);
    pinMode(BOARD_Rot1, OUTPUT);
    pinMode(BOARD_Rot2, OUTPUT);

    digitalWrite(BOARD_Logic_Relay, HIGH);
    digitalWrite(BOARD_Power_Relay, HIGH);
    pwmWrite(BOARD_PWM, 0);

    pwmSetMode(PWM_MODE_MS);
    pwmSetClock(19);         // Diviseur d'horloge : 19.2 MHz / (19 * 1024) ≈ 986 Hz (~1 kHz)

    double Kp = 31.8;
    double Ki = 15.0;
    double Kd = 0.3;
    double Ts = 1.0 / 300.0; // 0.00333 seconde

    double integrale = 0.0;
    double erreur_prec = 0.0;

    while (running) {
    	int32_t actuel = angleActuel.load();
		int32_t erreur = angleCible.load() - actuel;

		if (fabs(erreur) < 0.5) {
			piloterMoteur(0);
			integrale = 0.0;
		} else {
			integrale += erreur * Ts;
			double derivee = (erreur - erreur_prec) / Ts;

			double commande = (Kp * erreur) + (Ki * integrale) + (Kd * derivee);
			piloterMoteur(commande);
		}

		erreur_prec = erreur;
		delayMicroseconds(3333); // Pause de 3.33 ms (= 300 Hz)
    }
    digitalWrite(BOARD_Logic_Relay, LOW);
    digitalWrite(BOARD_Power_Relay, LOW);
    pwmWrite(BOARD_PWM, 0);
}

void ecritureEcran() {
    while (running) {
    	cout << "Angle actuel : " << angleActuel.load(memory_order_relaxed) << endl;

    	usleep(1000);
    }
}

void lectureConsole() {
    string saisie;
    while (running && (cin >> saisie)) {
        if (saisie == "q") {
            running.store(false, memory_order_relaxed);
            break;
        }

        try {
            int32_t valeur = stoi(saisie);
            angleCible.store(valeur, memory_order_relaxed);
        } catch (...) {
            cout << "Entrée invalide (tapez un angle ou 'q' pour quitter)" << endl;
        }
    }
}

int main() {
    wiringPiSetup();
    std::signal(SIGINT, signal_handler);
	std::signal(SIGTERM, signal_handler);

    thread thCommSTM32(commSTM32);
    thread thMotorPID(motorPID);
    thread thEcritureEcran(ecritureEcran);
    thread thLectureConsole(lectureConsole);

    setPrioriteTR(thCommSTM32, 80);
    setPrioriteTR(thMotorPID, 90);
    setPrioriteTR(thEcritureEcran, 50);
    setPrioriteTR(thLectureConsole, 50);

    while(running){}

    thCommSTM32.join();
    thMotorPID.join();
    thEcritureEcran.join();
    thLectureConsole.join();

    return 0;
}

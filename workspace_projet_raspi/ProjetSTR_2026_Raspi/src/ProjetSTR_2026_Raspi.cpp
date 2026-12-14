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
#include <algorithm>
#include <cmath>
#include "rtUtil.h"

using namespace std;

constexpr int PIN_TX = 4;
constexpr int PIN_RX = 5;

constexpr int BOARD_Logic_Relay = 0;
constexpr int BOARD_Power_Relay = 2;
constexpr int BOARD_PWM 		= 26;
constexpr int BOARD_Rot1 		= 21;
constexpr int BOARD_Rot2 		= 22;

#define DEMI_PERIODE_CLK_NS   	43000   	// Demi-période de l'horloge de communication
#define DUREE_TRAME_NS   		3300000   	// Durée complète maximale d'une trame
#define DUREE_PID_NS   			3300000   	// Durée entre 2 cycles PID
#define TIMEOUT_COMM_NS     	3300000   	// Timeout d'attente STM32

constexpr int COMM_LIMIT        = 20;		// max comm ratées
constexpr int PWM_FORCE_MIN     = 200;   	// PWN min de mouvement
constexpr int SAME_ANGLE_LIMIT  = 45;    	// durée en cycles avant détection de blocage

atomic<bool> running{true};
atomic<int32_t> angleActuel{0};
atomic<int32_t> angleCible{0};
atomic<bool> angleRecu{true};

int commTimeout = 0;                     	// nb pertes de communication
int sameAngleCount = 0;                  	// nb cycles sans mouvement avec commande PWM
int32_t lastAngle = 0;                   	// save dernier angle

void setPrioriteTR(thread& th, int priorite) {
    sched_param params{priorite};
    pthread_setschedparam(th.native_handle(), SCHED_FIFO, &params);
}

bool problemDetection(int32_t angle, int pwm, bool angleReceived) {
    if (angleReceived) { //trop de timeout comm STM32
        commTimeout = 0;
    } else {
    	commTimeout++;
    	if (commTimeout > COMM_LIMIT){
    		return true;
    	}
    }

    if (abs(pwm) > PWM_FORCE_MIN && abs(angle - lastAngle) <= 1) { //détection de blocage
        sameAngleCount++;
        if (sameAngleCount > SAME_ANGLE_LIMIT)
            return true;
    } else {
        sameAngleCount = 0;
    }

    lastAngle = angle;
    return false;
}

int32_t lire_angle() {
    uint32_t data = 0;

    //var pour timeout
    int64_t t_debut_ns = 0;
    int64_t t_now_ns = 0;

    now_ns(&t_debut_ns);

    // 1. attente état repos STM32 (RX -> HIGH)
    while (digitalRead(PIN_RX) != HIGH) {
        if (!running)
        	return angleActuel.load(memory_order_relaxed);
        now_ns(&t_now_ns);
        if ((t_now_ns - t_debut_ns) > TIMEOUT_COMM_NS) { //timeout
            angleRecu.store(false, memory_order_relaxed);
            return angleActuel.load(memory_order_relaxed);
        }
    }

    // 2. demande communication (TX -> LOW)
    digitalWrite(PIN_TX, LOW);
    now_ns(&t_debut_ns); //

    // 3. attente du ok STM32 (RX -> LOW)
    while (digitalRead(PIN_RX) != LOW) {
        if (!running) {
            digitalWrite(PIN_TX, HIGH);
            return angleActuel.load(memory_order_relaxed);
        }
        now_ns(&t_now_ns);
        if ((t_now_ns - t_debut_ns) > TIMEOUT_COMM_NS) { //timeout
            digitalWrite(PIN_TX, HIGH);
            angleRecu.store(false, memory_order_relaxed);
            return angleActuel.load(memory_order_relaxed);
        }
    }
	int64_t reveil_ns = 0;
	now_ns(&reveil_ns);

    // 4. Lire les 32 bits
    for (int i = 0; i < 32; i++) {
    	reveil_ns+=DEMI_PERIODE_CLK_NS;
        digitalWrite(PIN_TX, HIGH);
        sleep_until(reveil_ns);

        reveil_ns+=DEMI_PERIODE_CLK_NS;
        digitalWrite(PIN_TX, LOW);
        if (digitalRead(PIN_RX) == HIGH) {
            data |= (1U << i);
        }
        sleep_until(reveil_ns);
    }

    // 5. remise TX au repos (HIGH)
    digitalWrite(PIN_TX, HIGH);
    angleRecu.store(true, memory_order_relaxed);
    return static_cast<int32_t>(data);
}

void piloterMoteur(int commande) {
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

    pwmWrite(BOARD_PWM, fabs(commande));
}

void commSTM32() {
	int64_t reveil_ns = 0;
	now_ns(&reveil_ns);

    pinMode(PIN_TX, OUTPUT);
    digitalWrite(PIN_TX, HIGH);
    pinMode(PIN_RX, INPUT);

    while (running) {
    	reveil_ns += DUREE_TRAME_NS;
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

    // Paramètres Ziegler-Nichols ("no overshoot")
    double Ku = 41.0;
    double Tu = 0.117;

    double Kp = 0.2 * Ku;
    double Ki = ((2.0 / 5.0) * Ku) / Tu;
    double Kd = (Ku * Tu) / 15.0;
    double Ts = DUREE_TRAME_NS / 1e9;

    const double PWM_MAX = 1023.0;
    const double I_MAX = PWM_MAX / Ki;

    double integrale = 0.0;
    double erreur[6] = {0.0, 0.0, 0.0, 0.0, 0.0, 0.0};

    int64_t reveil_ns = 0;
    now_ns(&reveil_ns);

    while (running) {
        int32_t actuel = angleActuel.load();
        erreur[0] = static_cast<double>(angleCible.load() - actuel);
        reveil_ns += DUREE_TRAME_NS;
        int commandePWM = 0;

        if (std::fabs(erreur[0]) < 0.5) {
            piloterMoteur(0);
            integrale = 0.0;
        } else {
            integrale += erreur[0] * Ts;
            integrale = std::clamp(integrale, -I_MAX, I_MAX);

            double derivee = (137.0 * erreur[0]
                            - 300.0 * erreur[1]
                            + 300.0 * erreur[2]
                            - 200.0 * erreur[3]
                            +  75.0 * erreur[4]
                            -  12.0 * erreur[5]) / (60.0 * Ts);

            double commandeCalculee = (Kp * erreur[0]) + (Ki * integrale) + (Kd * derivee);
            commandePWM = static_cast<int>(commandeCalculee);
            piloterMoteur(commandePWM);
        }

        if (problemDetection(actuel, commandePWM, angleRecu.load(memory_order_relaxed))) {
            piloterMoteur(0);
            running.store(false, memory_order_relaxed);
            cerr << "[ERREUR] Defaillance communication ou blocage moteur detecte !" << endl;
            break;
        }

        for (int i = 5; i > 0; --i) {
            erreur[i] = erreur[i - 1];
        }
        sleep_until(reveil_ns);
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
    while (running) {
    	if(cin >> saisie){ //bloquant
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
}

int main() {
    wiringPiSetup();

    thread thCommSTM32(commSTM32);
    thread thMotorPID(motorPID);
    thread thEcritureEcran(ecritureEcran);
    thread thLectureConsole(lectureConsole);

    setPrioriteTR(thCommSTM32, 80);
    setPrioriteTR(thMotorPID, 90);
    setPrioriteTR(thEcritureEcran, 50);
    setPrioriteTR(thLectureConsole, 50);

    while(running){
    	usleep(500); //éviter attente active
    }

    thCommSTM32.join();
    thMotorPID.join();
    thEcritureEcran.join();
    thLectureConsole.join();

    return 0;
}

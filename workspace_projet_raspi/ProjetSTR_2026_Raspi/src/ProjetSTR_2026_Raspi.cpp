#include <iostream>
#include <wiringPi.h>
#include <thread>
#include <atomic>
#include <pthread.h>

using namespace std;

atomic<bool> running{true};

void setPrioriteTR(thread& th, int priorite) {
    sched_param params{priorite};
    pthread_setschedparam(th.native_handle(), SCHED_FIFO, &params);
}

void commSTM32() {
    while (running) {
    	//TO DO
    }
}

void motorPID() {
    while (running) {
    	//TO DO
    }
}

void lectureEcran() {
    while (running) {
    	//TO DO
    }
}

int main() {
    wiringPiSetup();

    thread thCommSTM32(commSTM32);
    thread thMotorPID(motorPID);
    thread thLectureEcran(lectureEcran);

    setPrioriteTR(thCommSTM32, 85);
    setPrioriteTR(thMotorPID, 80);
    setPrioriteTR(thLectureEcran, 50);

    cout << "Programme actif pendant 10s..." << endl;
    delay(10000);

    running = false;
    thCommSTM32.join();
    thMotorPID.join();
    thLectureEcran.join();

    return 0;
}

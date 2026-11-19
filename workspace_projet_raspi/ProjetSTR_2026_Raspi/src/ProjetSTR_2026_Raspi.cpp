//============================================================================
// Name        : ProjetSTR_2026_Raspi.cpp
//============================================================================

#include <iostream>
#include "unistd.h"
#include <wiringPi.h>

using namespace std;

int main() {
	cout << "!!!Hello World!!!" << endl; // prints !!!Hello World!!!

	struct sched_param params;
	params.sched_priority = 90;
	sched_setscheduler(getpid(),SCHED_FIFO, &params);

	sched_getparam(getpid(), &params);
	cout << "Priorité: " << params.sched_priority <<endl;


	wiringPiSetup();
	return 0;
}

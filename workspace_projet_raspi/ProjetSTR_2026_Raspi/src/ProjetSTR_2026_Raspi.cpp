//============================================================================
// Name        : ProjetSTR_2026_Raspi.cpp
// Author      : theov
// Version     :
// Copyright   : Your copyright notice
// Description : Hello World in C++, Ansi-style
//============================================================================

#include <iostream>
#include <wiringPi.h>

using namespace std;

int main() {
	cout << "!!!Hello World!!!" << endl; // prints !!!Hello World!!!
	wiringPiSetup();
	return 0;
}

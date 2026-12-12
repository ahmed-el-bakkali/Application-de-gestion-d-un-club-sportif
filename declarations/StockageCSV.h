#pragma once
#include <vector>
#include "Adherent.h"
#include "Seance.h"
#include "Reservation.h"

using namespace std;

void charger(vector<Adherent>& adherents, vector<Seance>& seances,vector<Reservation>& reservations);

bool enregistrer(const vector<Adherent>& adherents, const vector<Seance>& seances,const vector<Reservation>& reservations);

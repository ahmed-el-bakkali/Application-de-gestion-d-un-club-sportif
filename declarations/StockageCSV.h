#pragma once
#include <vector>
#include <memory>
#include "Adherent.h"
#include "Seance.h"
#include "Reservation.h"

using namespace std;

using ListeSeances = vector<unique_ptr<Seance>>;

void charger(vector<Adherent>& adherents, ListeSeances& seances, vector<Reservation>& reservations);

bool enregistrer(const vector<Adherent>& adherents, const ListeSeances& seances,
                 const vector<Reservation>& reservations);

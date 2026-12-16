#pragma once
#include "StockageCSV.h"

void menuAdherents(vector<Adherent>& adherents);
void menuSeances(ListeSeances& seances);
void menuReservations(const ListeSeances& seances, vector<Reservation>& reservations);

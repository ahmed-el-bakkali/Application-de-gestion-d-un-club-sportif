#include "../declarations/Seance.h"

using namespace std;

Seance::Seance(int idSeance, string sport, string date,string heure, int capacite): idSeance(idSeance), sport(sport), date(date), heure(heure), capacite(capacite) {}

int Seance::getIdSeance() const {
    return idSeance;
}

string Seance::getSport() const {
    return sport;
}

string Seance::getDate() const {
    return date;
}

string Seance::getHeure() const {
    return heure;
}

int Seance::getCapacite() const {
    return capacite;
}

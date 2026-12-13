#include "../declarations/Seance.h"

using namespace std;

Seance::Seance(int idSeance, string sport, string date, string heure)
    : idSeance(idSeance), sport(sport), date(date), heure(heure) {}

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

SeanceCollective::SeanceCollective(int id, string sport, string date, string heure, int capacite)
    : Seance(id, sport, date, heure), capacite(capacite) {}

int SeanceCollective::getCapacite() const {
    return capacite;
}

string SeanceCollective::getType() const {
    return "collective";
}

int SeanceIndividuelle::getCapacite() const {
    return 1;
}

string SeanceIndividuelle::getType() const {
    return "individuelle";
}

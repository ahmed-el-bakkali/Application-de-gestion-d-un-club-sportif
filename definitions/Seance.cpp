#include "../declarations/Seance.h"

using namespace std;

Seance::Seance(int idSeance, string sport, string date, string heure){
    this->idSeance = idSeance;
    this->sport = sport;
    this->date = date;
    this->heure = heure;
}

int Seance::getIdSeance() const {    return idSeance;   }
string Seance::getSport() const {   return sport;   }
string Seance::getDate() const {    return date;    }
string Seance::getHeure() const {    return heure;  }
string SeanceCollective::getCapacite() const { return capacite; }
string SeanceCollective::getType() const { return "collective"; }
string SeanceIndividuelle::getCapacite() const { return "1"; }
string SeanceIndividuelle::getType() const { return "individuelle"; }

SeanceCollective::SeanceCollective(int id, string sport, string date, string heure, string capacite)
    : Seance(id, sport, date, heure){
    this->capacite = capacite;
}

#pragma once
#include <string>

using namespace std;

class Seance {
    int idSeance;
    string sport;
    string date;
    string heure;
    int capacite;

public:
    Seance(int idSeance, string sport, string date, string heure, int capacite);

    int getIdSeance() const;
    string getSport() const;
    string getDate() const;
    string getHeure() const;
    int getCapacite() const;
};

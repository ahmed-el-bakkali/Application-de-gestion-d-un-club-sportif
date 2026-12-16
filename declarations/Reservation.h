#pragma once
#include <string>

using namespace std;

class Reservation {
    string idAdherent;
    string idSeance;

public:
    Reservation(string idAdherent, string idSeance);

    string getIdAdherent() const;
    string getIdSeance() const;
};

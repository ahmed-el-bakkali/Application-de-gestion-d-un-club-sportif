#pragma once
#include <string>

using namespace std;

class Adherent {

    int idAdherent;
    string prenom;
    string nom;
    int age;
    string dateInscription;

public:

    Adherent(int idAdherent, string prenom, string nom, int age, string dateInscription);
    int getIdAdherent() const;
    string getPrenom() const;
    string getNom() const;
    int getAge() const;
    string getDateInscription() const;
    
};

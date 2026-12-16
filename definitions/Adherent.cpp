#include "../declarations/Adherent.h"

using namespace std;

Adherent::Adherent(int idAdherent, string prenom, string nom, string age, string dateInscription){
    this->idAdherent = idAdherent;
    this->prenom = prenom;
    this->nom = nom;
    this->age = age;
    this->dateInscription = dateInscription;
}

int Adherent::getIdAdherent() const {
    return idAdherent;
}

string Adherent::getPrenom() const {
    return prenom;
}

string Adherent::getNom() const {
    return nom;
}

string Adherent::getAge() const {
    return age;
}

string Adherent::getDateInscription() const {
    return dateInscription;
}

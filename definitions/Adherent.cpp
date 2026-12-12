#include "../declarations/Adherent.h"

using namespace std;

Adherent::Adherent(int idAdherent, string prenom, string nom,int age, string dateInscription)
    : idAdherent(idAdherent), prenom(prenom), nom(nom), age(age),dateInscription(dateInscription) {}

int Adherent::getIdAdherent() const {
    return idAdherent;
}

string Adherent::getPrenom() const {
    return prenom;
}

string Adherent::getNom() const {
    return nom;
}

int Adherent::getAge() const {
    return age;
}

string Adherent::getDateInscription() const {
    return dateInscription;
}

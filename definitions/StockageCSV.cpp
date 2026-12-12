#include "../declarations/StockageCSV.h"
#include <fstream>

using namespace std;

void charger(vector<Adherent>& adherents, vector<Seance>& seances,vector<Reservation>& reservations) {
    

    ifstream fichierAdherents("stockage/adherents.csv");
    int id, age;
    string prenom, nom, dateInscription;
    char separateur;

    while (fichierAdherents >> id >> separateur) {
        getline(fichierAdherents, prenom, ';');
        getline(fichierAdherents, nom, ';');
        fichierAdherents >> age >> separateur;
        getline(fichierAdherents, dateInscription);
        if (fichierAdherents) {
            adherents.push_back(Adherent(id, prenom, nom, age, dateInscription));
        }
    }

    ifstream fichierSeances("stockage/seances.csv");
    string sport, date, heure;
    int capacite;

    while (fichierSeances >> id >> separateur) {
        getline(fichierSeances, sport, ';');
        getline(fichierSeances, date, ';');
        getline(fichierSeances, heure, ';');
        fichierSeances >> capacite;
        if (!fichierSeances) break;

        if (capacite > 0) {
            seances.push_back(Seance(id, sport, date, heure, capacite));
        }
    }

    ifstream fichierReservations("stockage/reservations.csv");
    int idAdherent, idSeance;

    while (fichierReservations >> idAdherent >> separateur >> idSeance) {
        reservations.push_back(Reservation(idAdherent, idSeance));
    }
}

bool enregistrer(const vector<Adherent>& adherents, const vector<Seance>& seances,
                 const vector<Reservation>& reservations) {
    
    ofstream fichierAdherents("stockage/adherents.csv");
    ofstream fichierSeances("stockage/seances.csv");
    ofstream fichierReservations("stockage/reservations.csv");
    if (!fichierAdherents || !fichierSeances || !fichierReservations) {
        return false;
    }

    for (const Adherent& a : adherents) {
        fichierAdherents << a.getIdAdherent() << ';' << a.getPrenom() << ';'
                         << a.getNom() << ';' << a.getAge() << ';'
                         << a.getDateInscription() << '\n';
    }
    for (const Seance& s : seances) {
        fichierSeances << s.getIdSeance() << ';'
                       << s.getSport() << ';' << s.getDate() << ';'
                       << s.getHeure() << ';' << s.getCapacite() << '\n';
    }
    for (const Reservation& r : reservations) {
        fichierReservations << r.getIdAdherent() << ';' << r.getIdSeance() << '\n';
    }

    fichierAdherents.close();
    fichierSeances.close();
    fichierReservations.close();
    return fichierAdherents && fichierSeances && fichierReservations;
}

#include "../declarations/StockageCSV.h"
#include <fstream>
#include <sstream>

using namespace std;

stringstream lireCSV(string chemin) {
    ifstream fichier(chemin);
    stringstream donnees;
    char c;
    while (fichier.get(c)) {
        if (c == ';') c = ' ';
        donnees << c;
    }
    return donnees;
}

void charger(vector<Adherent>& adherents, ListeSeances& seances, vector<Reservation>& reservations) {
    stringstream fa = lireCSV("stockage/adherents.csv");
    int id;
    string prenom, nom, age, date;
    while (fa >> id >> prenom >> nom >> age >> date) {
        adherents.push_back(Adherent(id, prenom, nom, age, date));
    }

    stringstream fs = lireCSV("stockage/seances.csv");
    string sport, heure, capacite, type;
    while (fs >> id >> sport >> date >> heure >> capacite >> type) {
        if (type == "collective") {
            seances.push_back(make_unique<SeanceCollective>(id, sport, date, heure, capacite));
        } else {
            seances.push_back(make_unique<SeanceIndividuelle>(id, sport, date, heure));
        }
    }

    stringstream fr = lireCSV("stockage/reservations.csv");
    string adherent, seance;
    while (fr >> adherent >> seance) {
        reservations.push_back(Reservation(adherent, seance));
    }
}

void enregistrer(const vector<Adherent>& adherents, const ListeSeances& seances,
                 const vector<Reservation>& reservations) {
    ofstream fa("stockage/adherents.csv");
    for (int i = 0; i < adherents.size(); i++) {
        fa << adherents[i].getIdAdherent() << ';' << adherents[i].getPrenom() << ';' << adherents[i].getNom()
           << ';' << adherents[i].getAge() << ';' << adherents[i].getDateInscription() << '\n';
    }

    ofstream fs("stockage/seances.csv");
    for (int i = 0; i < seances.size(); i++) {
        fs << seances[i]->getIdSeance() << ';' << seances[i]->getSport() << ';' << seances[i]->getDate()
           << ';' << seances[i]->getHeure() << ';' << seances[i]->getCapacite() << ';' << seances[i]->getType() << '\n';
    }

    ofstream fr("stockage/reservations.csv");
    for (int i = 0; i < reservations.size(); i++) {
        fr << reservations[i].getIdAdherent() << ';' << reservations[i].getIdSeance() << '\n';
    }
}

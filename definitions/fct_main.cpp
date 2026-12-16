#include "../declarations/fct_main.h"
#include <iostream>
#include <sstream>

using namespace std;

void ajouterAdherent(vector<Adherent>& adherents) {
    int id = adherents.size() + 1;
    string prenom, nom, age, date;
    cout << "Prenom : ";
    cin >> prenom;
    cout << "Nom de famille : ";
    cin >> nom;
    cout << "Age : ";
    cin >> age;
    cout << "Date d'inscription : ";
    cin >> date;

    adherents.push_back(Adherent(id, prenom, nom, age, date));
    cout << "Adherent ajoute avec l'ID " << id << ".\n";
}

void menuAdherents(vector<Adherent>& adherents) {
    while (cin) {
        cout << "\n--- Adherents ---\n1. Ajouter un adherent\n2. Lister les adherents\n3. Retour\n";
        string choix;
        cout << "Votre choix : ";
        cin >> choix;
        if (choix == "1") ajouterAdherent(adherents);
        if (choix == "2") {
            for (int i = 0; i < adherents.size(); i++) {
                cout << adherents[i].getIdAdherent() << " - " << adherents[i].getPrenom() << " " << adherents[i].getNom()
                     << " | Age : " << adherents[i].getAge() << " | Inscription : " << adherents[i].getDateInscription() << '\n';
            }
        }
        if (choix == "3") return;
    }
}

void ajouterSeance(ListeSeances& seances) {
    int id = seances.size() + 1;
    string sport, date, heure, type;
    cout << "Sport : ";
    cin >> sport;
    cout << "Date : ";
    cin >> date;
    cout << "Heure : ";
    cin >> heure;
    cout << "Type de seance (1. Collective, 2. Individuelle) : ";
    cin >> type;

    if (type == "1") {
        string capacite;
        cout << "Nombre maximal d'adherents : ";
        cin >> capacite;
        seances.push_back(make_unique<SeanceCollective>(id, sport, date, heure, capacite));
    } else {
        seances.push_back(make_unique<SeanceIndividuelle>(id, sport, date, heure));
    }
    cout << "Seance ajoutee avec l'ID " << id << ".\n";
}

void menuSeances(ListeSeances& seances) {
    while (cin) {
        cout << "\n--- Seances ---\n1. Ajouter une seance\n2. Lister les seances\n3. Retour\n";
        string choix;
        cout << "Votre choix : ";
        cin >> choix;
        if (choix == "1") ajouterSeance(seances);
        if (choix == "2") {
            for (int i = 0; i < seances.size(); i++) {
                cout << seances[i]->getIdSeance() << " - " << seances[i]->getSport() << " le " << seances[i]->getDate()
                     << " a " << seances[i]->getHeure() << " | Type : " << seances[i]->getType()
                     << " | Maximum d'adherents : " << seances[i]->getCapacite() << '\n';
            }
        }
        if (choix == "3") return;
    }
}

bool seanceComplete(const string& id, const ListeSeances& seances, const vector<Reservation>& reservations) {
    for (int i = 0; i < seances.size(); i++) {
        if (to_string(seances[i]->getIdSeance()) != id) continue;

        int capacite = 0;
        istringstream(seances[i]->getCapacite()) >> capacite;
        int placesPrises = 0;
        for (int j = 0; j < reservations.size(); j++) {
            if (reservations[j].getIdSeance() == id) ++placesPrises;
        }
        return placesPrises >= capacite;
    }
    return false;
}

void menuReservations(const ListeSeances& seances, vector<Reservation>& reservations) {
    while (cin) {
        cout << "\n--- Reservations ---\n1. Reserver une seance\n2. Lister les reservations\n3. Retour\n";
        string choix;
        cout << "Votre choix : ";
        cin >> choix;
        if (choix == "1") {
            string adherent, seance;
            cout << "ID de l'adherent : ";
            cin >> adherent;
            cout << "ID de la seance : ";
            cin >> seance;
            if (seanceComplete(seance, seances, reservations)) {
                cout << "Seance complete.\n";
                continue;
            }
            reservations.push_back(Reservation(adherent, seance));
            cout << "Reservation ajoutee.\n";
        }
        if (choix == "2") {
            for (int i = 0; i < reservations.size(); i++) {
                cout << reservations[i].getIdAdherent();
            }
        }
        if (choix == "3") return;
    }
}

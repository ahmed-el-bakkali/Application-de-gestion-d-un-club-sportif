#include "../declarations/StockageCSV.h"
#include <fstream>
#include <sstream>
#include <cstdio>
#include <cerrno>
#include <sys/stat.h>
#include <iostream>

using namespace std;

void charger(vector<Adherent>& adherents, ListeSeances& seances, vector<Reservation>& reservations) {
    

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
    string ligne, sport, date, heure;
    int capacite;

    while (getline(fichierSeances, ligne)) {
        istringstream entree(ligne);
        entree >> id >> separateur;
        getline(entree, sport, ';');
        getline(entree, date, ';');
        getline(entree, heure, ';');
        if (!(entree >> capacite)) continue;

        // Les anciens fichiers ne contiennent pas la colonne type.
        string type = "collective";
        if (entree >> separateur && separateur == ';') entree >> type;
        if (type == "individuelle") {
            seances.push_back(make_unique<SeanceIndividuelle>(id, sport, date, heure));
        } else if (type == "collective" && capacite > 0) {
            seances.push_back(make_unique<SeanceCollective>(id, sport, date, heure, capacite));
        }
    }

    ifstream fichierReservations("stockage/reservations.csv");
    int idAdherent, idSeance;

    while (fichierReservations >> idAdherent >> separateur >> idSeance) {
        reservations.push_back(Reservation(idAdherent, idSeance));
    }
}

namespace {
const string fichiers[] = {"stockage/adherents.csv", "stockage/seances.csv",
                           "stockage/reservations.csv"};

bool ecrireTemporaires(const vector<Adherent>& adherents, const ListeSeances& seances,
                       const vector<Reservation>& reservations) {
    ofstream fichierAdherents(fichiers[0] + ".tmp");
    ofstream fichierSeances(fichiers[1] + ".tmp");
    ofstream fichierReservations(fichiers[2] + ".tmp");
    if (!fichierAdherents || !fichierSeances || !fichierReservations) {
        return false;
    }

    for (const Adherent& a : adherents) {
        fichierAdherents << a.getIdAdherent() << ';' << a.getPrenom() << ';'
                         << a.getNom() << ';' << a.getAge() << ';'
                         << a.getDateInscription() << '\n';
    }
    for (const auto& ptr : seances) {
        const Seance& s = *ptr;
        fichierSeances << s.getIdSeance() << ';'
                       << s.getSport() << ';' << s.getDate() << ';'
                       << s.getHeure() << ';' << s.getCapacite() << ';' << s.getType() << '\n';
    }
    for (const Reservation& r : reservations) {
        fichierReservations << r.getIdAdherent() << ';' << r.getIdSeance() << '\n';
    }

    fichierAdherents.close();
    fichierSeances.close();
    fichierReservations.close();
    return fichierAdherents && fichierSeances && fichierReservations;
}

bool absent(const string& chemin) {
    struct stat infos;
    return stat(chemin.c_str(), &infos) != 0 && errno == ENOENT;
}

bool remplacerFichiers() {
    int remplaces = 0;
    for (const string& nom : fichiers) {
        string copie = nom + ".bak";
        string temporaire = nom + ".tmp";
        if (!absent(nom)) {
            struct stat infos;
            if (stat(nom.c_str(), &infos) != 0 || !S_ISREG(infos.st_mode)) break;
            if (rename(nom.c_str(), copie.c_str()) != 0) break;
        }
        if (rename(temporaire.c_str(), nom.c_str()) != 0) break;
        ++remplaces;
    }

    if (remplaces == 3) {
        for (const string& nom : fichiers) {
            if (!absent(nom + ".bak") && remove((nom + ".bak").c_str()) != 0)
                cerr << "Impossible de supprimer " << nom << ".bak\n";
        }
        return true;
    }

    // Annuler les remplacements, y compris la sauvegarde du fichier en cours.
    for (int i = remplaces; i >= 0; --i) {
        string nom = fichiers[i];
        string copie = nom + ".bak";
        if (i < remplaces && remove(nom.c_str()) != 0)
            cerr << "Impossible de retirer " << nom << '\n';
        if (!absent(copie) && rename(copie.c_str(), nom.c_str()) != 0)
            cerr << "Restauration impossible. Sauvegarde conservee dans " << copie << '\n';
    }
    return false;
}
}

bool enregistrer(const vector<Adherent>& adherents, const ListeSeances& seances,
                 const vector<Reservation>& reservations) {
    // Ne jamais ecraser une sauvegarde laissee par un enregistrement interrompu.
    for (const string& nom : fichiers) {
        if (!absent(nom + ".bak") || !absent(nom + ".tmp")) {
            cerr << "Verifiez les fichiers .bak et .tmp de " << nom << '\n';
            return false;
        }
    }
    if (ecrireTemporaires(adherents, seances, reservations) && remplacerFichiers()) return true;

    for (const string& nom : fichiers) remove((nom + ".tmp").c_str());
    return false;
}

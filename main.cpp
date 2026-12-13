#include "declarations/StockageCSV.h"
#include <iostream>

using namespace std;

string lireTexte(string question) {
    string texte;
    while (cout << question && getline(cin, texte)) {
        if (texte.find_first_not_of(" \t") != string::npos && texte.find(';') == string::npos) {
            return texte;
        }
        cout << "Saisissez un texte non vide sans point-virgule.\n";
    }
    return "";
}

int lireEntier(string question) {
    int nombre;
    string reste;
    while (cin) {
        cout << question;
        if (cin >> nombre) {
            getline(cin, reste);
            if (nombre > 0 && reste.find_first_not_of(" \t") == string::npos) {
                return nombre;
            }
        } else {
            if (cin.eof()) return 0;
            cin.clear();
            getline(cin, reste);
        }
        cout << "Saisissez un entier positif.\n";
    }
    return 0;
}

// Renvoie -1 si une partie de la date ou de l'heure contient autre chose que des chiffres.
int lireChiffres(const string& texte, int debut, int longueur) {
    int valeur = 0;
    for (int i = debut; i < debut + longueur; ++i) {
        if (texte[i] < '0' || texte[i] > '9') return -1;
        valeur = valeur * 10 + (texte[i] - '0');
    }
    return valeur;
}

bool dateValide(const string& date) {
    if (date.size() != 10 || date[2] != '/' || date[5] != '/') return false;
    int jour = lireChiffres(date, 0, 2);
    int mois = lireChiffres(date, 3, 2);
    int annee = lireChiffres(date, 6, 4);
    if (annee < 1 || mois < 1 || mois > 12) return false;

    int joursParMois[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (annee % 400 == 0 || (annee % 4 == 0 && annee % 100 != 0)) {
        joursParMois[1] = 29;
    }
    return jour >= 1 && jour <= joursParMois[mois - 1];
}

string lireDate(string question) {
    string date;
    while (cout << question && getline(cin, date)) {
        if (dateValide(date)) return date;
        cout << "Date invalide. Saisissez une date existante au format JJ/MM/AAAA.\n";
    }
    return "";
}

string lireHeure() {
    string heure;
    while (cout << "Heure (HH:MM) : " && getline(cin, heure)) {
        if (heure.size() == 5 && heure[2] == ':') {
            int h = lireChiffres(heure, 0, 2);
            int m = lireChiffres(heure, 3, 2);
            if (h >= 0 && h < 24 && m >= 0 && m < 60) return heure;
        }
        cout << "Heure invalide. Saisissez une heure de 00:00 a 23:59 (HH:MM).\n";
    }
    return "";
}

void ajouterAdherent(vector<Adherent>& adherents) {
    string prenom = lireTexte("Prenom : ");
    string nom = lireTexte("Nom de famille : ");
    int age = lireEntier("Age : ");
    string dateInscription = lireDate("Date d'inscription (JJ/MM/AAAA) : ");
    if (!cin) return;
    int id = 1;
    if (!adherents.empty()) id = adherents.back().getIdAdherent() + 1;
    adherents.push_back(Adherent(id, prenom, nom, age, dateInscription));
    cout << "Adherent ajoute avec l'ID " << id << ".\n";
}

void listerAdherents(const vector<Adherent>& adherents) {
    if (adherents.empty()) cout << "Aucun adherent.\n";
    for (const Adherent& a : adherents) {
        cout << a.getIdAdherent() << " - " << a.getPrenom() << " " << a.getNom()
             << " | Age : " << a.getAge()
             << " | Date d'inscription : " << a.getDateInscription() << '\n';
    }
}

void ajouterSeance(ListeSeances& seances) {
    string sport = lireTexte("Sport : ");
    string date = lireDate("Date (JJ/MM/AAAA) : ");
    string heure = lireHeure();
    if (!cin) return;

    int id = 1;
    if (!seances.empty()) id = seances.back()->getIdSeance() + 1;
    int type;
    do {
        type = lireEntier("Type de seance (1. Collective, 2. Individuelle) : ");
        if (!cin) return;
        if (type > 2) cout << "Choix invalide.\n";
    } while (type > 2);

    if (type == 1) {
        int capacite = lireEntier("Nombre maximal d'adherents : ");
        if (!cin) return;
        seances.push_back(make_unique<SeanceCollective>(id, sport, date, heure, capacite));
    } else {
        seances.push_back(make_unique<SeanceIndividuelle>(id, sport, date, heure));
    }
    cout << "Seance ajoutee avec l'ID " << id << ".\n";
}

void listerSeances(const ListeSeances& seances) {
    if (seances.empty()) cout << "Aucune seance.\n";
    for (const auto& ptr : seances) {
        const Seance& s = *ptr;
        cout << s.getIdSeance() << " - " << s.getSport() << " le " << s.getDate() << " a " << s.getHeure()
             << " | Type : " << s.getType() << " | Maximum d'adherents : " << s.getCapacite() << '\n';
    }
}

bool adherentExiste(const vector<Adherent>& adherents, int id) {
    for (const Adherent& m : adherents) {
        if (m.getIdAdherent() == id) return true;
    }
    return false;
}

bool reservationPossible(int idAdherent, const Seance& seance,
                         const vector<Reservation>& reservations) {
    int placesPrises = 0;
    for (const Reservation& r : reservations) {
        if (r.getIdSeance() != seance.getIdSeance()) continue;
        if (r.getIdAdherent() == idAdherent) {
            cout << "Cet adherent a deja reserve cette seance.\n";
            return false;
        }
        ++placesPrises;
    }
    if (placesPrises >= seance.getCapacite()) {
        cout << "Seance complete. Le nombre maximal d'adherents est atteint.\n";
        return false;
    }
    return true;
}

void reserver(const vector<Adherent>& adherents, const ListeSeances& seances,
              vector<Reservation>& reservations) {
    int idAdherent = lireEntier("ID de l'adherent : ");
    int idSeance = lireEntier("ID de la seance : ");
    if (!adherentExiste(adherents, idAdherent)) {
        cout << "Adherent introuvable.\n";
        return;
    }
    for (const auto& seance : seances) {
        if (seance->getIdSeance() == idSeance) {
            if (reservationPossible(idAdherent, *seance, reservations)) {
                reservations.push_back(Reservation(idAdherent, idSeance));
                cout << "Reservation ajoutee.\n";
            }
            return;
        }
    }
    cout << "Seance introuvable.\n";
}

void listerReservations(const vector<Reservation>& reservations) {
    if (reservations.empty()) cout << "Aucune reservation.\n";
    for (const Reservation& r : reservations) {
        cout << "Adherent " << r.getIdAdherent() << " - Seance " << r.getIdSeance() << '\n';
    }
}

void menuAdherents(vector<Adherent>& adherents) {
    while (cin) {
        cout << "\n--- Adherents ---\n"
             << "1. Ajouter un adherent\n"
             << "2. Lister les adherents\n"
             << "3. Retour au menu principal\n";
        switch (lireEntier("Votre choix : ")) {
            case 1: ajouterAdherent(adherents); break;
            case 2: listerAdherents(adherents); break;
            case 3: return;
            default: cout << "Choix invalide.\n";
        }
    }
}

void menuSeances(ListeSeances& seances) {
    while (cin) {
        cout << "\n--- Seances ---\n"
             << "1. Ajouter une seance\n"
             << "2. Lister les seances\n"
             << "3. Retour au menu principal\n";
        switch (lireEntier("Votre choix : ")) {
            case 1: ajouterSeance(seances); break;
            case 2: listerSeances(seances); break;
            case 3: return;
            default: cout << "Choix invalide.\n";
        }
    }
}

void menuReservations(const vector<Adherent>& adherents, const ListeSeances& seances,
                      vector<Reservation>& reservations) {
    while (cin) {
        cout << "\n--- Reservations ---\n"
             << "1. Reserver une seance\n"
             << "2. Lister les reservations\n"
             << "3. Retour au menu principal\n";
        switch (lireEntier("Votre choix : ")) {
            case 1: reserver(adherents, seances, reservations); break;
            case 2: listerReservations(reservations); break;
            case 3: return;
            default: cout << "Choix invalide.\n";
        }
    }
}

int main() {
    vector<Adherent> adherents;
    ListeSeances seances;
    vector<Reservation> reservations;
    charger(adherents, seances, reservations);

    bool quitter = false;
    while (cin && !quitter) {
        cout << "\n--- Club sportif ---\n"
             << "1. Gestion des adherents\n"
             << "2. Gestion des seances\n"
             << "3. Gestion des reservations\n"
             << "4. Enregistrer et quitter\n";
        int choix = lireEntier("Votre choix : ");
        if (!cin) break;
        switch (choix) {
            case 1: menuAdherents(adherents); break;
            case 2: menuSeances(seances); break;
            case 3: menuReservations(adherents, seances, reservations); break;
            case 4:
                if (enregistrer(adherents, seances, reservations)) {
                    cout << "Donnees enregistrees.\n";
                    quitter = true;
                } else {
                    cout << "Erreur d'enregistrement dans le dossier stockage.\n";
                }
                break;
            default: cout << "Choix invalide.\n";
        }
    }
    return 0;
}

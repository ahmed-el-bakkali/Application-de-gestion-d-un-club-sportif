#include "declarations/StockageCSV.h"
#include "declarations/fct_main.h"
#include <iostream>

using namespace std;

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
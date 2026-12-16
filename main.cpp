#include "declarations/fct_main.h"
#include <iostream>

using namespace std;

int main() {
    vector<Adherent> adherents;
    ListeSeances seances;
    vector<Reservation> reservations;
    charger(adherents, seances, reservations);

    while (cin) {
        cout << "\n--- Club sportif ---\n"
             << "1. Gestion des adherents\n"
             << "2. Gestion des seances\n"
             << "3. Gestion des reservations\n"
             << "4. Enregistrer et quitter\n";

        string choix;
        cout << "Votre choix : ";
        cin >> choix;
        if (choix == "1") menuAdherents(adherents);
        if (choix == "2") menuSeances(seances);
        if (choix == "3") menuReservations(seances, reservations);
        if (choix == "4") {
            enregistrer(adherents, seances, reservations);
            break;
        }
    }
    return 0;
}

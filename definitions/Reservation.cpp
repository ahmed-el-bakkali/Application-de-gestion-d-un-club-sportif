#include "../declarations/Reservation.h"

Reservation::Reservation(string idAdherent, string idSeance){
    this->idAdherent = idAdherent;
    this->idSeance = idSeance;
}

string Reservation::getIdAdherent() const {
    return idAdherent;
}

string Reservation::getIdSeance() const {
    return idSeance;
}

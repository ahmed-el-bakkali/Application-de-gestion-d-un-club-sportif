#include "../declarations/Reservation.h"

Reservation::Reservation(int idAdherent, int idSeance): idAdherent(idAdherent), idSeance(idSeance) {}

int Reservation::getIdAdherent() const {
    return idAdherent;
}

int Reservation::getIdSeance() const {
    return idSeance;
}

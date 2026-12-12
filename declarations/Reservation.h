#pragma once

class Reservation {
    int idAdherent;
    int idSeance;

public:
    Reservation(int idAdherent, int idSeance);

    int getIdAdherent() const;
    int getIdSeance() const;
};

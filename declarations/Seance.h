#pragma once
#include <string>

using namespace std;

class Seance {
    int idSeance;
    string sport;
    string date;
    string heure;

public:
    Seance(int idSeance, string sport, string date, string heure);
    virtual ~Seance() = default;

    int getIdSeance() const;
    string getSport() const;
    string getDate() const;
    string getHeure() const;
    virtual string getCapacite() const = 0;
    virtual string getType() const = 0;
};

class SeanceCollective : public Seance {
    string capacite;

public:
    SeanceCollective(int id, string sport, string date, string heure, string capacite);
    string getCapacite() const override;
    string getType() const override;
};

class SeanceIndividuelle : public Seance {
public:
    using Seance::Seance;
    string getCapacite() const override;
    string getType() const override;
};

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
    virtual int getCapacite() const = 0;
    virtual string getType() const = 0;
};

class SeanceCollective : public Seance {
    int capacite;

public:
    SeanceCollective(int id, string sport, string date, string heure, int capacite);
    int getCapacite() const override;
    string getType() const override;
};

class SeanceIndividuelle : public Seance {
public:
    using Seance::Seance;
    int getCapacite() const override;
    string getType() const override;
};

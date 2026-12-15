#pragma once
#include "StockageCSV.h"
#include <string>

using namespace std;

string lireTexte(string question);

int lireEntier(string question);

int lireChiffres(const string& texte, int debut, int longueur);

bool dateValide(const string& date);

string lireDate(string question);

string lireHeure();

void ajouterAdherent(vector<Adherent>& adherents);

void listerAdherents(const vector<Adherent>& adherents);

void ajouterSeance(ListeSeances& seances);

void listerSeances(const ListeSeances& seances);

bool adherentExiste(const vector<Adherent>& adherents, int id);

bool reservationPossible(int idAdherent, const Seance& seance, const vector<Reservation>& reservations);

void reserver(const vector<Adherent>& adherents, const ListeSeances& seances, vector<Reservation>& reservations);

void listerReservations(const vector<Reservation>& reservations);

void menuAdherents(vector<Adherent>& adherents);

void menuSeances(ListeSeances& seances);

void menuReservations(const vector<Adherent>& adherents, const ListeSeances& seances,vector<Reservation>& reservations);

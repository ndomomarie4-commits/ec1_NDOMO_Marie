#include "devis.hpp"

#include "montants.hpp"   // montantLigne, montantRemise, montantTVA (exercice 1)

#include <algorithm>
#include <limits>
#include <string>
#include <vector>

bool validerLigne(const Ligne& l, std::string& erreur)
{
    if (l.designation.empty()) {
        erreur = "designation vide";
        return false;
    }
    if (std::find(UNITES_AUTORISEES.begin(), UNITES_AUTORISEES.end(), l.unite)
        == UNITES_AUTORISEES.end()) {
        erreur = "unite inconnue : " + l.unite;
        return false;
    }
    if (l.quantite <= 0) {
        erreur = "quantite invalide";
        return false;
    }
    if (l.personnes <= 0) {
        erreur = "nombre de personnes invalide";
        return false;
    }
    if (l.prixUnitaire <= 0) {
        erreur = "prix unitaire invalide";
        return false;
    }
    if (l.genre == Genre::Fourniture && l.personnes != 1) {
        erreur = "personnes doit valoir 1 pour une fourniture";
        return false;
    }
    if (l.genre == Genre::MainOeuvre && l.unite != "j" && l.unite != "h") {
        erreur = "unite de main-d'oeuvre : j ou h";
        return false;
    }
    return true;
}

bool sousTotal(const Section& s, Montant& resultat, std::string& erreur)
{
    Montant total = 0;

    for (std::size_t i = 0; i < s.lignes.size(); ++i) {
        const Ligne& l = s.lignes[i];
        std::string motif;

        if (!validerLigne(l, motif)) {
            erreur = "ligne " + std::to_string(i + 1) + " : " + motif;
            return false;
        }

        Montant m = 0;
        if (!montantLigne(l.quantite, l.personnes, l.prixUnitaire, m, motif)) {
            // typiquement "depassement de capacite" (produit d'une ligne)
            erreur = "ligne " + std::to_string(i + 1) + " : " + motif;
            return false;
        }

        // test AVANT d'additionner : apres, le debordement serait deja un comportement indefini
        if (m > std::numeric_limits<Montant>::max() - total) {
            erreur = "depassement de capacite";
            return false;
        }
        total += m;
    }

    resultat = total;   // section vide : 0 et true
    return true;
}

bool calculerDevis(const Devis& d, Totaux& totaux, std::vector<Montant>& sousTotaux,
                   std::string& erreur)
{
    if (d.sections.empty()) {
        erreur = "devis vide";
        return false;
    }
    if (d.remiseCentiemes < 0 || d.remiseCentiemes > TAUX_MAX_CENTIEMES) {
        erreur = "remise invalide";
        return false;
    }

    // tout en local : totaux et sousTotaux ne changent qu'en cas de succes
    std::vector<Montant> locaux;
    Montant htBrut = 0;

    for (std::size_t k = 0; k < d.sections.size(); ++k) {
        Montant st = 0;
        std::string motif;
        if (!sousTotal(d.sections[k], st, motif)) {
            erreur = "section " + std::to_string(k + 1) + " : " + motif;
            return false;
        }
        if (st > std::numeric_limits<Montant>::max() - htBrut) {
            erreur = "depassement de capacite";
            return false;
        }
        htBrut += st;
        locaux.push_back(st);
    }

    if (htBrut == 0) {
        erreur = "devis vide";
        return false;
    }

    Montant remise = montantRemise(htBrut, d.remiseCentiemes);
    Montant htNet  = htBrut - remise;
    Montant tva    = montantTVA(htNet, d.exonere);

    totaux.htBrut = htBrut;
    totaux.remise = remise;
    totaux.htNet  = htNet;
    totaux.tva    = tva;
    totaux.ttc    = htNet + tva;

    sousTotaux = locaux;
    return true;
}

const Ligne* ligneLaPlusChere(const Section& s)
{
    if (s.lignes.empty())
        return nullptr;

    std::size_t best = 0;
    Montant maxi = montantBrut(s.lignes[0]);

    for (std::size_t i = 1; i < s.lignes.size(); ++i) {
        Montant m = montantBrut(s.lignes[i]);
        if (m > maxi) {            // strict : la premiere gagne en cas d'egalite
            maxi = m;
            best = i;
        }
    }
    return &s.lignes[best];        // adresse d'un element de s.lignes, pas d'une copie
}

void trierParMontantDecroissant(Section& s)
{
    // tri par insertion, stable : on ne decale que si le precedent est STRICTEMENT plus petit
    for (std::size_t i = 1; i < s.lignes.size(); ++i) {
        Ligne cle = s.lignes[i];
        Montant mCle = montantBrut(cle);

        std::size_t j = i;
        while (j > 0 && montantBrut(s.lignes[j - 1]) < mCle) {
            s.lignes[j] = s.lignes[j - 1];
            --j;
        }
        s.lignes[j] = cle;
    }
}